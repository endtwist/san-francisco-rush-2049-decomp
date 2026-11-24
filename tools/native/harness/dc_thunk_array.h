/*
 * dc_thunk_array.h -- arrays of records the loaders own, for the hand entries of the harness.
 *
 * Tables of the loaded resources (animation records, frames, palettes) are arrays of native records in host order that the loaders own and register
 * with nat_foreign_add (elem_n64 / elem_host: the N64 and the native record size). The state a case imports has them as the words of the image. An entry
 * does what the loader does: dc_array_load reads `count` records of `n64_size` bytes at the N64 address through the address accessors, turns each into
 * the native record with `fill`, and registers the array; dc_array_store removes it after the call and writes the records back with `spill` (only the
 * words that changed).
 */
#ifndef DC_THUNK_ARRAY_H
#define DC_THUNK_ARRAY_H
#include <stdlib.h>
#include <string.h>
#include "native/nat_thunk.h"

typedef struct DcBytes {
    u32 n64;
    u32 n;
    u8 *buf;
    u8 *orig;
} DcBytes;

static inline u8 *dc_bytes_load(DcBytes *t, u32 n64, u32 n)
{
    u32 i;

    t->n64 = n64;
    t->n = n;
    t->buf = (u8 *)malloc(n ? n : 4);
    t->orig = (u8 *)malloc(n ? n : 4);
    for (i = 0; i + 4 <= n; i += 4) {
        u32 w = nt_rd32(n64 + i);

        t->buf[i] = (u8)(w >> 24);
        t->buf[i + 1] = (u8)(w >> 16);
        t->buf[i + 2] = (u8)(w >> 8);
        t->buf[i + 3] = (u8)w;
    }
    memcpy(t->orig, t->buf, n);
    return t->buf;
}

static inline void dc_bytes_store(DcBytes *t)
{
    u32 i;

    for (i = 0; i + 4 <= t->n; i += 4) {
        if (memcmp(t->buf + i, t->orig + i, 4) != 0)
            nt_wr32(t->n64 + i, ((u32)t->buf[i] << 24) | ((u32)t->buf[i + 1] << 16) | ((u32)t->buf[i + 2] << 8) | t->buf[i + 3]);
    }
    free(t->buf);
    free(t->orig);
}

static inline u32 dc_be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static inline u32 dc_be16(const u8 *p) { return (u32)((p[0] << 8) | p[1]); }
static inline void dc_put32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static inline void dc_put16(u8 *p, u32 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }

typedef void (*DcFill)(void *host, const u8 *be);
typedef void (*DcSpill)(u8 *be, const void *host);

typedef struct DcArray {
    DcBytes bytes;
    u32 count, n64_size, host_size;
    u8 *host;
    DcSpill spill;
} DcArray;

static inline void *dc_array_load(DcArray *t, u32 n64, u32 count, u32 n64_size, u32 host_size, DcFill fill, DcSpill spill)
{
    u32 i;

    t->count = count;
    t->n64_size = n64_size;
    t->host_size = host_size;
    t->spill = spill;
    dc_bytes_load(&t->bytes, n64, count * n64_size);
    t->host = (u8 *)calloc(count ? count : 1, host_size);
    for (i = 0; i < count; i++)
        fill(t->host + (size_t)i * host_size, t->bytes.buf + (size_t)i * n64_size);
    nat_foreign_add(n64, count * n64_size, t->host, count * host_size, n64_size, host_size, "thunk array");
    return t->host;
}

static inline void dc_array_store(DcArray *t)
{
    u32 i;

    nat_foreign_remove(t->host);
    for (i = 0; i < t->count; i++)
        t->spill(t->bytes.buf + (size_t)i * t->n64_size, t->host + (size_t)i * t->host_size);
    free(t->host);
    dc_bytes_store(&t->bytes);
}
#endif
