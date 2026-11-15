/**
 * A fake deterministic "game" for protocol tests: its state is a 64-bit hash chain over the canonical inputs
 * and events of every tick, with a snapshot per tick for rollback. No ROM data, no game code.
 */
import {
  CanonLog,
  FNV64_OFFSET,
  fnv1a64Words,
  packInput,
  type TickInputs,
} from '../../lib/protocol/index.js';

export const GAME_SEED = 0x2049n;

export function stepHash(state: bigint, t: TickInputs): bigint {
  const words: number[] = [t.tick];
  for (const e of t.events) words.push(e.type, e.seat);
  for (const p of t.inputs) words.push(Math.floor(p / 65536), p & 0xffff);
  return fnv1a64Words(words, state ^ FNV64_OFFSET);
}

export class FakeGame {
  tick = -1;
  state = GAME_SEED;
  private snaps = new Map<number, bigint>();
  /** Test hook: corrupt the state the first time tick >= corruptAt is simulated canonically. */
  corruptAt: number | null = null;
  corrupted = false;
  resyncs = 0;
  rollbacks = 0;

  step(ti: TickInputs): void {
    if (ti.tick !== this.tick + 1) throw new Error(`step ${ti.tick} after ${this.tick}`);
    let h = stepHash(this.state, ti);
    if (this.corruptAt !== null && !this.corrupted && ti.canonical && ti.tick >= this.corruptAt) {
      h ^= 0xdead_beef_0bad_f00dn; // a one-off memory glitch the hash vote must catch
      this.corrupted = true;
    }
    this.state = h;
    this.tick = ti.tick;
    this.snaps.set(ti.tick, h);
    if (this.snaps.size > 4000) this.snaps.delete(this.snaps.keys().next().value as number);
  }

  /** Restore the state before tick t (after t-1). */
  restore(t: number): void {
    this.rollbacks++;
    this.state = t <= 0 ? GAME_SEED : this.snaps.get(t - 1)!;
    if (this.state === undefined) throw new Error(`no snapshot for ${t - 1}`);
    this.tick = t - 1;
  }

  /** Re-sync: throw everything away and rebuild from the match start (fast-forward through the log). */
  reset(): void {
    this.resyncs++;
    this.state = GAME_SEED;
    this.tick = -1;
    this.snaps.clear();
  }

  hashAfter(t: number): bigint {
    const h = this.snaps.get(t);
    if (h === undefined) throw new Error(`no snapshot for tick ${t}`);
    return h;
  }
}

/** Independent replay of a canonical log: the hash any honest peer must have after tick upTo. */
export function replay(log: CanonLog, upTo: number): bigint {
  let s = GAME_SEED;
  for (let t = 0; t <= upTo; t++) {
    const r = log.get(t);
    if (!r) throw new Error(`log has no tick ${t}`);
    s = stepHash(s, { tick: t, inputs: r.inputs, events: r.events, canonical: true });
  }
  return s;
}

/** Deterministic fake pad for seat s at tick t: holds a value for ~20 ticks, then changes. */
export function fakePad(seat: number, t: number): number {
  let x = Math.imul((seat + 1) * 0x9e3779b1 + Math.floor(t / 20) * 0x85ebca6b, 0xc2b2ae35) >>> 0;
  x ^= x >>> 15;
  const buttons = x & 0x7ffff;
  const sx = ((x >>> 8) % 161) - 80;
  const sy = ((x >>> 16) % 161) - 80;
  return packInput(buttons, sx, sy);
}
