import type { Ctx, ServerConfig } from './context.js';
import { HttpError } from './http.js';

/**
 * Fixed-window rate limit on a store counter (one INCR per check). `key` is an IP or a player id.
 * Throws 429 with Retry-After when over the limit.
 */
export async function rateLimit(ctx: Ctx, bucket: keyof ServerConfig['limits'], key: string): Promise<void> {
  const [max, windowSec] = ctx.config.limits[bucket];
  const win = Math.floor(ctx.now() / 1000 / windowSec);
  const n = await ctx.store.incr(`rl:${bucket}:${key}:${win}`, windowSec + 1);
  if (n > max) {
    const retry = Math.max(1, Math.ceil((win + 1) * windowSec - ctx.now() / 1000));
    throw new HttpError(429, 'rate_limited', `too many requests (${bucket}); retry in ${retry}s`, {
      'retry-after': String(retry),
    });
  }
}
