/**
 * The canonical input log every peer keeps (host and non-host alike), seat-kind bookkeeping from timeline
 * events, and the client prediction tracker that decides which ticks must be rolled back.
 */
import { fnv1a64, FNV64_OFFSET } from './hash64.js';
import {
  EV_AI_TAKEOVER,
  EV_HUMAN_RETURN,
  EV_PARK,
  NEUTRAL_INPUT,
  type CanonTick,
  type PackedInput,
  type SeatKind,
  type TimelineEvent,
} from './types.js';

/** Apply one timeline event to a seat-kind array (in place). Events on seats of the wrong kind are no-ops. */
export function applyEvent(kinds: SeatKind[], ev: TimelineEvent): void {
  const k = kinds[ev.seat];
  if (k === undefined) return;
  if (ev.type === EV_AI_TAKEOVER && k === 'human') kinds[ev.seat] = 'ai';
  else if (ev.type === EV_PARK && k === 'human') kinds[ev.seat] = 'parked';
  else if (ev.type === EV_HUMAN_RETURN && (k === 'ai' || k === 'parked')) kinds[ev.seat] = 'human';
  // EV_HOST_CHANGE changes no seat kind.
}

export function sameInputs(a: readonly PackedInput[], b: readonly PackedInput[]): boolean {
  if (a.length !== b.length) return false;
  for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false;
  return true;
}

export function sameTick(a: CanonTick, b: CanonTick): boolean {
  if (a.tick !== b.tick || a.substituted !== b.substituted || a.events.length !== b.events.length)
    return false;
  for (let i = 0; i < a.events.length; i++) {
    if (a.events[i].type !== b.events[i].type || a.events[i].seat !== b.events[i].seat) return false;
  }
  return sameInputs(a.inputs, b.inputs);
}

export type AddResult = 'new' | 'dup' | 'conflict' | 'ahead' | 'stale';

/**
 * Canonical ticks, dense from tick 0. Out-of-order arrivals wait in `ahead` until the gap closes.
 * A tick is replaced only by a tick from a higher host epoch (host migration after a partial loss); the
 * caller rolls back to it. Epoch per tick is kept for that rule.
 */
export class CanonLog {
  private ticks: CanonTick[] = [];
  private epochs: number[] = [];
  private ahead = new Map<number, { rec: CanonTick; epoch: number }>();
  private eventTicks: number[] = [];

  constructor(
    readonly seatCount: number,
    readonly initialKinds: readonly SeatKind[],
  ) {}

  /** Last contiguous canonical tick + 1 (0 = none). */
  get next(): number {
    return this.ticks.length;
  }
  get last(): number {
    return this.ticks.length - 1;
  }

  get(tick: number): CanonTick | undefined {
    return this.ticks[tick];
  }

  slice(from: number, to: number): CanonTick[] {
    return this.ticks.slice(Math.max(0, from), to + 1);
  }

  add(rec: CanonTick, epoch: number): { result: AddResult; filled: CanonTick[] } {
    if (rec.inputs.length !== this.seatCount) return { result: 'stale', filled: [] };
    const t = rec.tick;
    if (t < this.ticks.length) {
      if (sameTick(this.ticks[t], rec)) return { result: 'dup', filled: [] };
      if (epoch <= this.epochs[t]) return { result: 'stale', filled: [] };
      this.ticks[t] = rec;
      this.epochs[t] = epoch;
      this.rebuildEventIndex();
      return { result: 'conflict', filled: [rec] };
    }
    if (t > this.ticks.length) {
      const prev = this.ahead.get(t);
      if (!prev || epoch > prev.epoch) this.ahead.set(t, { rec, epoch });
      if (this.ahead.size > 4096) this.ahead.delete(this.ahead.keys().next().value as number);
      return { result: 'ahead', filled: [] };
    }
    const filled = [rec];
    this.push(rec, epoch);
    for (;;) {
      const n = this.ahead.get(this.ticks.length);
      if (!n) break;
      this.ahead.delete(this.ticks.length);
      if (n.epoch < epoch) continue; // superseded by a newer host; it will resend
      this.push(n.rec, n.epoch);
      filled.push(n.rec);
    }
    for (const k of this.ahead.keys()) if (k < this.ticks.length) this.ahead.delete(k);
    return { result: 'new', filled };
  }

  /** Host epoch that produced tick t (undefined if not held). */
  epochAt(t: number): number | undefined {
    return this.epochs[t];
  }

  /**
   * Drop every tick >= base that came from an epoch older than `epoch` (and everything after it): those
   * ticks belong to a timeline the new host does not share. Returns the first dropped tick, or -1.
   */
  truncateOlder(base: number, epoch: number): number {
    let cut = -1;
    for (let t = Math.max(0, base); t < this.ticks.length; t++)
      if (this.epochs[t] < epoch) {
        cut = t;
        break;
      }
    if (cut < 0) return -1;
    this.ticks.length = cut;
    this.epochs.length = cut;
    for (const [k, v] of this.ahead) if (v.epoch < epoch) this.ahead.delete(k);
    this.rebuildEventIndex();
    return cut;
  }

  /** Host: append a freshly finalised tick. */
  append(rec: CanonTick, epoch: number): void {
    if (rec.tick !== this.ticks.length)
      throw new Error(`append out of order: ${rec.tick} != ${this.ticks.length}`);
    this.push(rec, epoch);
    this.ahead.delete(rec.tick);
  }

  private push(rec: CanonTick, epoch: number) {
    this.ticks.push(rec);
    this.epochs.push(epoch);
    if (rec.events.length) this.eventTicks.push(rec.tick);
  }

  private rebuildEventIndex() {
    this.eventTicks = [];
    for (const r of this.ticks) if (r.events.length) this.eventTicks.push(r.tick);
  }

  /** Seat kinds after applying the events of every tick <= `tick` (tick -1: the match's initial kinds). */
  kindsAfter(tick: number): SeatKind[] {
    const k = [...this.initialKinds];
    for (const et of this.eventTicks) {
      if (et > tick) break;
      for (const ev of this.ticks[et].events) applyEvent(k, ev);
    }
    return k;
  }

  /** All events in the log, in order, with their ticks. */
  allEvents(): { tick: number; type: number; seat: number }[] {
    const out = [];
    for (const et of this.eventTicks) for (const ev of this.ticks[et].events) out.push({ tick: et, ...ev });
    return out;
  }

  /** 64-bit digest of ticks 0..upTo (inclusive): two peers with the same digest hold the same timeline. */
  digest(upTo = this.last): bigint {
    let h = FNV64_OFFSET;
    const b = new Uint8Array(8);
    const dv = new DataView(b.buffer);
    for (let t = 0; t <= upTo && t < this.ticks.length; t++) {
      const r = this.ticks[t];
      dv.setUint32(0, r.tick);
      dv.setUint32(4, r.substituted);
      h = fnv1a64(b, h);
      for (const e of r.events) {
        dv.setUint32(0, e.type);
        dv.setUint32(4, e.seat);
        h = fnv1a64(b, h);
      }
      for (const p of r.inputs) {
        dv.setFloat64(0, p);
        h = fnv1a64(b, h);
      }
    }
    return h;
  }
}

/** Inputs the sim uses for one tick. */
export interface TickInputs {
  tick: number;
  inputs: PackedInput[];
  events: TimelineEvent[];
  canonical: boolean;
}

/**
 * Client prediction bookkeeping. The game asks for the inputs of tick t; if t is canonical it gets the
 * canonical record, otherwise a prediction (own seat: the local input scheduled for t; other humans: repeat
 * their last canonical input; drones / parked / empty: neutral) which is remembered. When the canonical tick
 * arrives and differs from what was used (inputs or any event), that tick is the rollback point.
 */
export class Predictor {
  private used = new Map<number, PackedInput[]>();
  /** Highest tick the game has simulated (predicted or canonical). */
  simTick = -1;

  constructor(
    private log: CanonLog,
    private localSeat: number,
  ) {}

  inputsFor(t: number, localInput: (tick: number) => PackedInput): TickInputs {
    if (t > this.simTick) this.simTick = t;
    const rec = this.log.get(t);
    if (rec) {
      this.used.delete(t);
      return { tick: t, inputs: rec.inputs, events: rec.events, canonical: true };
    }
    const last = this.log.last;
    const kinds = this.log.kindsAfter(last);
    const lastRec = last >= 0 ? this.log.get(last) : undefined;
    const inputs: PackedInput[] = [];
    for (let s = 0; s < this.log.seatCount; s++) {
      if (kinds[s] !== 'human') inputs.push(NEUTRAL_INPUT);
      else if (s === this.localSeat) inputs.push(localInput(t));
      else inputs.push(lastRec ? lastRec.inputs[s] : NEUTRAL_INPUT);
    }
    this.used.set(t, inputs);
    return { tick: t, inputs, events: [], canonical: false };
  }

  /** A canonical tick arrived. Returns true when the game simulated it with different inputs (roll back). */
  confirm(rec: CanonTick): boolean {
    const u = this.used.get(rec.tick);
    this.used.delete(rec.tick);
    if (!u) return false;
    return rec.events.length > 0 || !sameInputs(u, rec.inputs);
  }

  /** The game rolled back to `tick`: forget predictions at and after it (they will be made again). */
  rewind(tick: number): void {
    for (const k of this.used.keys()) if (k >= tick) this.used.delete(k);
    this.simTick = Math.min(this.simTick, tick - 1);
  }

  /** Number of ticks currently simulated on predictions. */
  get predictedCount(): number {
    return this.used.size;
  }
}
