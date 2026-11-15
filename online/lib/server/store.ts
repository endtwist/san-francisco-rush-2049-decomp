/**
 * Storage interface for lobby state. Two implementations:
 *  - UpstashStore (Redis over Upstash's REST API; production on Vercel, via the Marketplace integration),
 *  - MemoryStore (one process; local dev and tests; picked automatically when the Upstash env vars are unset).
 *
 * The operation set is deliberately small so both behave identically: string keys with TTLs, an atomic
 * compare-and-set for room documents (optimistic concurrency, no locks), fixed-window counters for rate
 * limits, a sorted set for the public room index, and per-player list mailboxes for signalling.
 * Every key has a TTL, so abandoned rooms, sessions and mailboxes vanish on their own.
 */

export type StoreOp =
  | { op: 'set'; key: string; value: string; ttlSec: number }
  | { op: 'del'; key: string }
  | { op: 'expire'; key: string; ttlSec: number }
  | { op: 'zadd'; key: string; score: number; member: string }
  | { op: 'zrem'; key: string; member: string };

export interface Store {
  readonly kind: 'memory' | 'upstash';
  ping(): Promise<boolean>;
  get(key: string): Promise<string | null>;
  mget(keys: string[]): Promise<(string | null)[]>;
  /** SET with TTL; with nx only if the key does not exist. Returns whether it was written. */
  set(key: string, value: string, ttlSec: number, opts?: { nx?: boolean }): Promise<boolean>;
  del(...keys: string[]): Promise<void>;
  /**
   * Atomically: if the key's current value equals `expected` (null = key absent), replace it with `value`
   * (null = delete) and set the TTL. Returns false when someone else changed it first.
   */
  cas(key: string, expected: string | null, value: string | null, ttlSec: number): Promise<boolean>;
  /** INCR in a fixed window: the counter gets the TTL when created. Returns the new count. */
  incr(key: string, ttlSec: number): Promise<number>;
  /** Members of a sorted set with score in [min, max], highest score first, at most `limit`. */
  zrangeDesc(key: string, min: number, max: number, limit: number): Promise<string[]>;
  zremBelow(key: string, maxScore: number): Promise<void>;
  /** Append to a list, keep only the newest `maxLen`, set the TTL. */
  push(key: string, values: string[], ttlSec: number, maxLen: number): Promise<void>;
  /** Pop up to `max` values from the head of a list (oldest first). */
  drain(key: string, max: number): Promise<string[]>;
  /** Several writes in one round trip (not atomic as a group; each op is). */
  batch(ops: StoreOp[]): Promise<void>;
}
