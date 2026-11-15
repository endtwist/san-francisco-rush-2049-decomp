/**
 * Host migration order (docs/101 sec. 6.5; owner: "next seat in a fixed order at the last canonical tick").
 *
 * The match request fixes `migrationOrder`: every human seat in seat order, cyclically, starting with the
 * host at tick 0 (host 5 of seats 1, 2, 5, 7 gives 5, 7, 1, 2). The lobby server uses the same rule when the
 * room's host leaves (lib/server/rooms.ts), so lobby host and timeline host agree.
 *
 * When the current host goes silent, each peer picks the first seat AFTER the current host in that cyclic order that (a) is still human at its last canonical tick and (b) has not
 * already failed as host. Because the order is fixed and the kinds come from the canonical log, every peer
 * picks the same seat (up to the last few unconfirmed ticks, which the claim/epoch rules below absorb).
 *
 * Epoch rules: every host claim increments the epoch; a higher epoch always wins; two claims with the same
 * epoch are decided by position in the migration order (earlier wins).
 */
import type { SeatKind } from './types.js';

export function buildMigrationOrder(seatKinds: readonly SeatKind[], hostSeat: number): number[] {
  const humans = seatKinds.map((k, s) => (k === 'human' ? s : -1)).filter((s) => s >= 0 && s !== hostSeat);
  return [hostSeat, ...humans.filter((s) => s > hostSeat), ...humans.filter((s) => s < hostSeat)];
}

/** The seat after `current` in cyclic seat order among `seats` (null if none other). */
export function nextSeatAfter(seats: readonly number[], current: number): number | null {
  const others = [...seats].filter((s) => s !== current).sort((a, b) => a - b);
  if (others.length === 0) return null;
  return others.find((s) => s > current) ?? others[0];
}

export function nextHostCandidate(
  order: readonly number[],
  current: number,
  kinds: readonly SeatKind[],
  excluded: ReadonlySet<number>,
): number | null {
  const n = order.length;
  if (n === 0) return null;
  const start = Math.max(0, order.indexOf(current));
  for (let k = 1; k <= n; k++) {
    const s = order[(start + k) % n];
    if (s === current || excluded.has(s)) continue;
    if (kinds[s] !== 'human') continue;
    return s;
  }
  return null;
}

/** Tie-break between two claimants of the same epoch: true if `a` outranks `b`. */
export function outranks(order: readonly number[], a: number, b: number): boolean {
  const ia = order.indexOf(a),
    ib = order.indexOf(b);
  return (ia < 0 ? 1e9 + a : ia) < (ib < 0 ? 1e9 + b : ib);
}
