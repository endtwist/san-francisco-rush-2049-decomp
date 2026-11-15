/**
 * 64-bit FNV-1a. Used for the desync checksums of the simulated game in tests and for log digests. The real
 * game hashes its sim regions (docs/101 sec. 3.6) in C with the same function, so values are comparable
 * across the JS and Wasm sides: offset basis 0xcbf29ce484222325, prime 0x100000001b3, bytes in order.
 */
const MASK = (1n << 64n) - 1n;
export const FNV64_OFFSET = 0xcbf29ce484222325n;
const FNV64_PRIME = 0x100000001b3n;

export function fnv1a64(bytes: Uint8Array, h: bigint = FNV64_OFFSET): bigint {
  for (let i = 0; i < bytes.length; i++) {
    h ^= BigInt(bytes[i]);
    h = (h * FNV64_PRIME) & MASK;
  }
  return h;
}

/** Hash a list of unsigned 32-bit words (big-endian bytes) onto `h`. */
export function fnv1a64Words(words: readonly number[], h: bigint = FNV64_OFFSET): bigint {
  const b = new Uint8Array(words.length * 4);
  const dv = new DataView(b.buffer);
  words.forEach((w, i) => dv.setUint32(i * 4, w >>> 0));
  return fnv1a64(b, h);
}

export function hex64(h: bigint): string {
  return h.toString(16).padStart(16, '0');
}
