/**
 * The room host's input timeline (docs/101 sec. 3.2, 6.5). The host browser simulates only its own game like
 * every peer; in addition it orders everyone's inputs per 60 Hz tick:
 *
 *  - tick T is finalised as soon as every connected human seat's input for T has arrived, or when the
 *    host's own clock reaches T + maxLateTicks, whichever is first;
 *  - a human seat whose input for T is missing at that point gets "repeat last": the newest input the host
 *    has received from that seat for any earlier tick (even one that arrived too late for its own tick), or
 *    else its canonical input of T-1. The tick records the substitution. Using the newest late input means
 *    a player whose link is slower than the wait budget still drives, just with extra delay, instead of
 *    having a frozen pad;
 *  - queued timeline events (AI takeover, park, human return, host change) are stamped on the next
 *    finalised tick and apply at its start on every peer;
 *  - inputs failing the range check (unknown button bits, impossible stick) are discarded (-> repeat last).
 *
 * Pure: no clock, no I/O. The session passes the host's tick in and ships the returned records.
 */
import { CanonLog, applyEvent } from './timeline.js';
import {
  NEUTRAL_INPUT,
  isValidInput,
  type CanonTick,
  type PackedInput,
  type SeatKind,
  type TimelineEvent,
} from './types.js';

export type SubmitResult = 'ok' | 'dup' | 'stale' | 'invalid' | 'too-early' | 'not-human';

/** How far ahead of the next unfinalised tick an input may be scheduled. */
const HORIZON = 240;

export interface HostStats {
  finalized: number;
  substituted: number[];
  invalid: number[];
  stale: number[];
}

export class HostTimeline {
  private kinds: SeatKind[];
  private lastInput: PackedInput[];
  private pending: Map<number, PackedInput>[];
  private connected: boolean[];
  private queued: TimelineEvent[] = [];
  /** Newest input received per seat (by tick), late or not. */
  private latest: { tick: number; input: PackedInput }[];
  readonly stats: HostStats;

  /**
   * @param log     the canonical log (shared with the session); the timeline appends to it
   * @param epoch   host epoch stamped on appended ticks
   */
  constructor(
    private log: CanonLog,
    private epoch: number,
    private opts: { inputDelay: number; maxLateTicks: number },
  ) {
    const n = log.seatCount;
    this.kinds = log.kindsAfter(log.last);
    const lastRec = log.last >= 0 ? log.get(log.last) : undefined;
    this.lastInput = Array.from({ length: n }, (_, s) => (lastRec ? lastRec.inputs[s] : NEUTRAL_INPUT));
    this.pending = Array.from({ length: n }, () => new Map<number, number>());
    this.connected = Array.from({ length: n }, () => true);
    this.latest = Array.from({ length: n }, () => ({ tick: -1, input: NEUTRAL_INPUT }));
    this.stats = {
      finalized: 0,
      substituted: new Array<number>(n).fill(0),
      invalid: new Array<number>(n).fill(0),
      stale: new Array<number>(n).fill(0),
    };
  }

  get next(): number {
    return this.log.next;
  }

  kindOf(seat: number): SeatKind {
    return this.kinds[seat];
  }

  /** Seat kinds the next finalised tick will start with (queued events applied). */
  pendingKinds(): SeatKind[] {
    const k = [...this.kinds];
    for (const ev of this.queued) applyEvent(k, ev);
    return k;
  }

  submit(seat: number, tick: number, input: PackedInput): SubmitResult {
    if (seat < 0 || seat >= this.log.seatCount) return 'invalid';
    if (tick > this.log.next + HORIZON) return 'too-early';
    if (!isValidInput(input)) {
      this.stats.invalid[seat]++;
      return 'invalid';
    }
    const lr = this.latest[seat];
    if (tick > lr.tick) {
      lr.tick = tick;
      lr.input = input;
    }
    if (tick < this.log.next) {
      if (tick === lr.tick) this.stats.stale[seat]++; // a fresh input that missed its tick (resends aren't counted)
      return 'stale';
    }
    const p = this.pending[seat];
    if (p.has(tick)) return 'dup'; // first copy wins; redundant resends carry the same value
    p.set(tick, input);
    return 'ok';
  }

  /** A seat the host has not heard from recently is not waited for (its ticks finalise at the deadline). */
  setConnected(seat: number, on: boolean): void {
    this.connected[seat] = on;
  }
  isConnected(seat: number): boolean {
    return this.connected[seat];
  }

  /** Stamp an event on the next finalised tick. Duplicates (same type and seat) already queued are ignored. */
  queueEvent(ev: TimelineEvent): void {
    if (this.queued.some((q) => q.type === ev.type && q.seat === ev.seat)) return;
    this.queued.push(ev);
  }

  /** Remove a queued (not yet stamped) event, e.g. a takeover whose seat came back before it applied. */
  cancelEvent(type: number, seat: number): boolean {
    const i = this.queued.findIndex((q) => q.type === type && q.seat === seat);
    if (i < 0) return false;
    this.queued.splice(i, 1);
    return true;
  }

  hasQueued(type: number, seat: number): boolean {
    return this.queued.some((q) => q.type === type && q.seat === seat);
  }

  /** Finalise every tick that is ready at host tick `hostTick`. Returns the new canonical ticks, in order. */
  advance(hostTick: number): CanonTick[] {
    const out: CanonTick[] = [];
    const n = this.log.seatCount;
    for (;;) {
      const T = this.log.next;
      if (T > hostTick + this.opts.inputDelay) break;
      const kinds = this.pendingKinds();
      let ready = true;
      for (let s = 0; s < n && ready; s++) {
        if (kinds[s] === 'human' && this.connected[s] && !this.pending[s].has(T)) ready = false;
      }
      if (!ready && hostTick < T + this.opts.maxLateTicks) break;

      const events = this.queued;
      this.queued = [];
      for (const ev of events) {
        // a seat changing hands starts from a clean pad
        if (kinds[ev.seat] !== this.kinds[ev.seat] && this.latest[ev.seat].tick < T) {
          this.latest[ev.seat] = { tick: T - 1, input: NEUTRAL_INPUT };
        }
      }
      this.kinds = kinds;
      const inputs: PackedInput[] = [];
      let substituted = 0;
      for (let s = 0; s < n; s++) {
        const p = this.pending[s];
        let v: PackedInput;
        if (this.kinds[s] !== 'human') v = NEUTRAL_INPUT;
        else if (p.has(T)) v = p.get(T)!;
        else {
          const lr = this.latest[s];
          v = lr.tick >= 0 && lr.tick < T ? lr.input : this.lastInput[s];
          substituted |= 1 << s;
          this.stats.substituted[s]++;
        }
        p.delete(T);
        inputs.push(v);
        this.lastInput[s] = v;
      }
      const rec: CanonTick = { tick: T, inputs, substituted, events };
      this.log.append(rec, this.epoch);
      this.stats.finalized++;
      out.push(rec);
    }
    return out;
  }
}
