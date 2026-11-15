/**
 * Clock sync to the timeline host. The timeline runs on the host's clock: tick = floor((hostClock - startMs)
 * / TICK_MS). A peer estimates hostClock - localClock from PING/PONG pairs, keeping the sample with the
 * smallest round trip among the recent ones (it has the least queueing error).
 */
export class ClockSync {
  private samples: { rtt: number; offset: number }[] = [];
  private fixed: number | null = null;

  constructor(private keep = 16) {}

  /** Host role: our own clock (plus a frozen offset after a migration) is the timeline clock. */
  freeze(offset: number): void {
    this.fixed = offset;
    this.samples = [];
  }
  unfreeze(): void {
    this.fixed = null;
    this.samples = [];
  }
  /**
   * The timeline host changed: keep the current estimate as a provisional sample (it is the old host's
   * clock, which the new host continues) until real samples from the new host replace it.
   */
  rebase(): void {
    const o = this.offset;
    this.fixed = null;
    this.samples = [{ rtt: 1e9, offset: o }];
  }
  get frozen(): boolean {
    return this.fixed !== null;
  }

  addSample(t0: number, hostClock: number, now: number): void {
    const rtt = Math.max(0, now - t0);
    this.samples.push({ rtt, offset: hostClock + rtt / 2 - now });
    if (this.samples.length > this.keep) this.samples.shift();
  }

  get offset(): number {
    if (this.fixed !== null) return this.fixed;
    if (this.samples.length === 0) return 0;
    let best = this.samples[0];
    for (const s of this.samples) if (s.rtt < best.rtt) best = s;
    return best.offset;
  }

  /** Smallest recent round trip (ms), or NaN with no samples. For the lobby's signal bars. */
  get rtt(): number {
    if (this.samples.length === 0) return NaN;
    return Math.min(...this.samples.map((s) => s.rtt));
  }

  get synced(): boolean {
    return this.fixed !== null || this.samples.length >= 3;
  }
}
