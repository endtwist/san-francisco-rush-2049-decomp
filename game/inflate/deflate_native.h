/*
 * deflate_native.h -- the game's zlib 1.0.4 compressor (game/inflate) on the native deflate state.
 *
 * internal_state / ct_data_s / tree_desc_s are the generated records of native/types.h (tools/native/heap_types.spec). The code
 * and length of a tree node share the bytes of its frequency and father (zlib's union): the model has one member for each pair,
 * so a node's `freq` member is also its `code` (ct_code) and its `dad` member its `len` (ct_len).
 */
#ifndef DEFLATE_NATIVE_H
#define DEFLATE_NATIVE_H
#include "native/types.h"

#define LENGTH_CODES 29
#define LITERALS 256
#define L_CODES (LITERALS + 1 + LENGTH_CODES)
#define D_CODES 30
#define BL_CODES 19
#define HEAP_SIZE (2 * L_CODES + 1)
#define END_BLOCK 256
#define STORED_BLOCK 0
#define STATIC_TREES 1
#define DYN_TREES 2
#define MAX_BITS 15
#define MAX_MATCH 258
#define MIN_MATCH 3
#define MIN_LOOKAHEAD (MAX_MATCH + MIN_MATCH + 1)

#define ct_code(n) ((n).freq)
#define ct_len(n) ((n).dad)


/* zlib bi_reverse: the low `len` bits of `code` in reverse order (len >= 1; the loop body runs once for a smaller len) */
static inline u32 bi_reverse(u32 code, s32 len)
{
    u32 res = 0;

    do {
        res |= code & 1;
        code >>= 1, res <<= 1;
    } while (--len > 0);
    return res >> 1;
}

/* zlib put_byte / send_bits / send_code on the state's bit buffer (Buf_size = 16 bits) */
#define Buf_size 16

static inline void put_byte(internal_state *s, u8 c)
{
    ((u8 *)s->pending_buf)[s->pending++] = c;
}

static inline void send_bits(internal_state *s, s32 value, s32 length)
{
    if (s->bi_valid > Buf_size - length) {
        s32 val = value;

        s->bi_buf = (u16)(s->bi_buf | (val << (s->bi_valid & 31)));
        put_byte(s, (u8)(s->bi_buf & 255));
        put_byte(s, (u8)(s->bi_buf >> 8));
        s->bi_buf = (u16)((u16)val >> ((Buf_size - (u32)s->bi_valid) & 31));
        s->bi_valid = (s32)((u32)s->bi_valid + ((u32)length - Buf_size));
    } else {
        s->bi_buf = (u16)(s->bi_buf | (value << (s->bi_valid & 31)));
        s->bi_valid += length;
    }
}

#define send_code(s, c, tree) send_bits((s), ct_code((tree)[c]), ct_len((tree)[c]))

/* The halfword arrays of the state (head, prev: the hash chains; d_buf: the match distances) are heap payloads, bytes of the arena that the original
 * stored as big-endian halfwords: element i of such a buffer, read and written in that byte order */
static inline u16 zbe16_get(const void *buf, u32 i)
{
    const u8 *p = (const u8 *)buf + 2u * i;
    return (u16)((p[0] << 8) | p[1]);
}
static inline void zbe16_put(void *buf, u32 i, u16 v)
{
    u8 *p = (u8 *)buf + 2u * i;
    p[0] = (u8)(v >> 8);
    p[1] = (u8)v;
}


#endif
