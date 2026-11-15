/* The in-memory store implements the async Store interface (same as the Upstash one), so its methods are async
 * without awaiting anything. */
/* eslint-disable @typescript-eslint/require-await */
import type { Store, StoreOp } from './store.js';

interface Entry {
  value: string | string[] | Map<string, number>;
  expiresAt: number;
}

/**
 * In-process store with Redis-like TTL semantics. Single-threaded JS makes every method atomic. Used for
 * local development and tests; on Vercel each instance would have its own copy, so production uses Upstash.
 */
export class MemoryStore implements Store {
  readonly kind = 'memory' as const;
  private data = new Map<string, Entry>();

  constructor(private now: () => number = Date.now) {}

  private live(key: string): Entry | undefined {
    const e = this.data.get(key);
    if (!e) return undefined;
    if (e.expiresAt <= this.now()) {
      this.data.delete(key);
      return undefined;
    }
    return e;
  }
  private exp(ttlSec: number) {
    return this.now() + ttlSec * 1000;
  }

  async ping() {
    return true;
  }

  async get(key: string) {
    const e = this.live(key);
    return e && typeof e.value === 'string' ? e.value : null;
  }

  async mget(keys: string[]) {
    return Promise.all(keys.map((k) => this.get(k)));
  }

  async set(key: string, value: string, ttlSec: number, opts: { nx?: boolean } = {}) {
    if (opts.nx && this.live(key)) return false;
    this.data.set(key, { value, expiresAt: this.exp(ttlSec) });
    return true;
  }

  async del(...keys: string[]) {
    for (const k of keys) this.data.delete(k);
  }

  async cas(key: string, expected: string | null, value: string | null, ttlSec: number) {
    const e = this.live(key);
    const cur = e && typeof e.value === 'string' ? e.value : null;
    if (cur !== expected) return false;
    if (value === null) this.data.delete(key);
    else this.data.set(key, { value, expiresAt: this.exp(ttlSec) });
    return true;
  }

  async incr(key: string, ttlSec: number) {
    const e = this.live(key);
    const n = (e && typeof e.value === 'string' ? Number(e.value) : 0) + 1;
    this.data.set(key, { value: String(n), expiresAt: e ? e.expiresAt : this.exp(ttlSec) });
    return n;
  }

  private zset(key: string, create: boolean): Map<string, number> | undefined {
    const e = this.live(key);
    if (e && e.value instanceof Map) return e.value;
    if (!create) return undefined;
    const m = new Map<string, number>();
    this.data.set(key, { value: m, expiresAt: Number.POSITIVE_INFINITY });
    return m;
  }

  async zrangeDesc(key: string, min: number, max: number, limit: number) {
    const z = this.zset(key, false);
    if (!z) return [];
    return [...z]
      .filter(([, s]) => s >= min && s <= max)
      .sort((a, b) => b[1] - a[1] || (a[0] < b[0] ? -1 : 1))
      .slice(0, limit)
      .map(([m]) => m);
  }

  async zremBelow(key: string, maxScore: number) {
    const z = this.zset(key, false);
    if (z) for (const [m, s] of z) if (s < maxScore) z.delete(m);
  }

  async push(key: string, values: string[], ttlSec: number, maxLen: number) {
    const e = this.live(key);
    const list = e && Array.isArray(e.value) ? e.value : [];
    list.push(...values);
    if (list.length > maxLen) list.splice(0, list.length - maxLen);
    this.data.set(key, { value: list, expiresAt: this.exp(ttlSec) });
  }

  async drain(key: string, max: number) {
    const e = this.live(key);
    if (!e || !Array.isArray(e.value)) return [];
    const out = e.value.splice(0, max);
    if (e.value.length === 0) this.data.delete(key);
    return out;
  }

  async batch(ops: StoreOp[]) {
    for (const o of ops) {
      switch (o.op) {
        case 'set':
          await this.set(o.key, o.value, o.ttlSec);
          break;
        case 'del':
          await this.del(o.key);
          break;
        case 'expire': {
          const e = this.live(o.key);
          if (e) e.expiresAt = this.exp(o.ttlSec);
          break;
        }
        case 'zadd':
          this.zset(o.key, true)!.set(o.member, o.score);
          break;
        case 'zrem':
          this.zset(o.key, false)?.delete(o.member);
          break;
      }
    }
  }

  /** Test helper: number of live keys. */
  size(): number {
    for (const k of [...this.data.keys()]) this.live(k);
    return this.data.size;
  }
}
