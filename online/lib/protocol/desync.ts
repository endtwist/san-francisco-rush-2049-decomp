/**
 * Desync detection (docs/101 sec. 3.6): every `hashInterval` ticks each peer hashes its sim state (64 bits)
 * after the canonical tick and sends it to the host. The host relays ALL votes for that tick (VERDICT); each
 * peer computes the outcome itself, so a lying host cannot frame a peer without the other peers noticing.
 *
 * Rule: the largest group of equal hashes is the majority. A tie between the largest groups is broken in
 * favour of the group that holds the earliest seat in the migration order (the host at tick 0 if it is still
 * voting). Peers outside the majority are "desynced": they re-sync by rebuilding their state from the
 * canonical log (fast-forward), and are dropped (seat -> drone) if it keeps happening.
 */

export interface Vote {
  seat: number;
  hash: bigint;
}

export interface Tally {
  majority: bigint | null;
  agree: number[];
  minority: number[];
  /** True when the top groups tied and the tie-break decided. */
  tieBroken: boolean;
}

export function tallyVotes(votes: readonly Vote[], order: readonly number[] = []): Tally {
  if (votes.length === 0) return { majority: null, agree: [], minority: [], tieBroken: false };
  const groups = new Map<bigint, number[]>();
  for (const v of votes) {
    const g = groups.get(v.hash);
    if (g) {
      if (!g.includes(v.seat)) g.push(v.seat);
    } else groups.set(v.hash, [v.seat]);
  }
  const rank = (s: number) => {
    const i = order.indexOf(s);
    return i < 0 ? 1000 + s : i;
  };
  let best: [bigint, number[]] | null = null;
  let tie = false;
  for (const [h, seats] of groups) {
    if (!best || seats.length > best[1].length) {
      best = [h, seats];
      tie = false;
      continue;
    }
    if (seats.length === best[1].length) {
      tie = true;
      if (Math.min(...seats.map(rank)) < Math.min(...best[1].map(rank))) best = [h, seats];
    }
  }
  const agree = [...best![1]].sort((a, b) => a - b);
  const minority = votes
    .map((v) => v.seat)
    .filter((s) => !agree.includes(s))
    .sort((a, b) => a - b);
  return { majority: best![0], agree, minority: [...new Set(minority)], tieBroken: tie };
}

/** Host-side collection of votes per hash tick. */
export class VoteBox {
  private votes = new Map<number, Map<number, bigint>>();
  private decided = new Map<number, Vote[]>();

  add(seat: number, tick: number, hash: bigint): void {
    if (this.decided.has(tick)) return;
    let m = this.votes.get(tick);
    if (!m) {
      m = new Map();
      this.votes.set(tick, m);
    }
    m.set(seat, hash);
  }

  isDecided(tick: number): boolean {
    return this.decided.has(tick);
  }
  decidedVotes(tick: number): Vote[] | undefined {
    return this.decided.get(tick);
  }

  /** Ticks whose votes are complete (every expected seat voted) or overdue (and have >= 2 votes). */
  ready(expected: (tick: number) => readonly number[], overdue: (tick: number) => boolean): number[] {
    const out: number[] = [];
    for (const [tick, m] of this.votes) {
      const exp = expected(tick);
      const complete = exp.length > 0 && exp.every((s) => m.has(s));
      if (complete || (overdue(tick) && (m.size >= 2 || exp.length <= 1))) out.push(tick);
    }
    return out.sort((a, b) => a - b);
  }

  decide(tick: number): Vote[] {
    const m = this.votes.get(tick) ?? new Map<number, bigint>();
    const v = [...m].map(([seat, hash]) => ({ seat, hash })).sort((a, b) => a.seat - b.seat);
    this.votes.delete(tick);
    this.decided.set(tick, v);
    // keep the decided set bounded
    if (this.decided.size > 64) this.decided.delete(this.decided.keys().next().value as number);
    return v;
  }
}
