/*
 * deflate_thunk.h -- the diffcheck thunks of the deflate units (pp_thunk_*): byte buffers behind the state's pointer members.
 *
 * The state (internal_state) is a native record; its window / prev / head / pending_buf / l_buf / d_buf members and the stream's
 * next_in / next_out point at raw heap bytes the model does not type (byte or halfword arrays whose size comes from the compression
 * level; the game allocates one size, windowBits 10 and memLevel 4). Native code uses them as host buffers. The harness hands a call
 * the N64 addresses, so a thunk binds a host copy of the bytes to the member for the call (dfl_bind), runs the function, writes the
 * bytes back into the state of the case (dfl_flush) and gives the member the N64 word its pointer now stands for (a function that
 * advances next_out or pending_out changes that word). Used only by the thunks, never by the converted functions.
 */
#ifndef DEFLATE_THUNK_H
#define DEFLATE_THUNK_H
#include <stdlib.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"

/* bytes of each buffer a thunk binds: the game's sizes are window 2048, prev 2048, head 4096, overlay 4096, bound with 16384 bytes of room (windowBits 10, memLevel 4) */
#define DFL_BUF_WINDOW 4608u
#define DFL_MAX_BIND 65536u

typedef struct DflBind {
    void **slot;      /* the state member */
    u32 n64;          /* the N64 address the member held */
    u8 *base;         /* host copy of the bytes at base_n64 (big-endian byte order, as the game reads them) */
    u8 *orig;         /* the copy as bound: a flush writes only what the call changed (the buffers overlay one another in the game's allocation) */
    u32 base_n64, len;
    int owns;         /* base was allocated by this bind */
    int is16;         /* the buffer is an array of halfwords: host order in base, big-endian in the state of the case */
} DflBind;

/* the host copy of `len` bytes at the address *slot holds, bound to *slot; the member is left alone when it holds 0 */
static inline u8 *dfl_bind(DflBind *b, void **slot, u32 len)
{
    u32 i;

    if (len > DFL_MAX_BIND)
        len = DFL_MAX_BIND;            /* a perturbed size outside the game's: the case fails on its own */
    b->slot = slot;
    b->n64 = *slot ? nat_map_n64(*slot) : 0;
    b->base = NULL;
    b->base_n64 = b->n64;
    b->len = len;
    b->owns = 1;
    b->is16 = 0;
    if (b->n64 == 0)
        return NULL;
    b->base = (u8 *)malloc(len ? len : 1);
    b->orig = NULL;
    if ((b->n64 & 3) == 0)
        for (i = 0; i < len; i += 4) {                 /* a word at a time: the bytes are in the word's big-endian order */
            u32 w = nt_rd32(b->n64 + i);
            u32 k;

            for (k = 0; k < 4 && i + k < len; k++)
                b->base[i + k] = (u8)(w >> (24 - 8 * k));
        }
    else
        for (i = 0; i < len; i++)
            b->base[i] = nt_rd8(b->n64 + i);
    b->orig = (u8 *)malloc(len ? len : 1);
    memcpy(b->orig, b->base, len);
    *slot = b->base;
    return b->base;
}

/* the same for an array of `len / 2` halfwords (prev, head, d_buf): host order in the copy */
static inline u16 *dfl_bind16(DflBind *b, void **slot, u32 len)
{
    u32 i;
    u16 *h;

    if (len > DFL_MAX_BIND)
        len = DFL_MAX_BIND;            /* a perturbed size outside the game's: the case fails on its own */
    b->slot = slot;
    b->n64 = *slot ? nat_map_n64(*slot) : 0;
    b->base = NULL;
    b->base_n64 = b->n64;
    b->len = len;
    b->owns = 1;
    b->is16 = 1;
    if (b->n64 == 0)
        return NULL;
    h = (u16 *)malloc(len ? len : 2);
    if ((b->n64 & 3) == 0)
        for (i = 0; i < len / 2; i += 2) {
            u32 w = nt_rd32(b->n64 + 2 * i);

            h[i] = (u16)(w >> 16);
            if (i + 1 < len / 2)
                h[i + 1] = (u16)w;
        }
    else
        for (i = 0; i < len / 2; i++)
            h[i] = nt_rd16(b->n64 + 2 * i);
    b->base = (u8 *)h;
    b->orig = (u8 *)malloc(len ? len : 2);
    memcpy(b->orig, h, len);
    *slot = h;
    return h;
}

/* a pointer member into the buffer of an already bound member (l_buf / d_buf / pending_out inside pending_buf) */
static inline void dfl_bind_inner(DflBind *b, void **slot, const DflBind *outer)
{
    b->slot = slot;
    b->n64 = *slot ? nat_map_n64(*slot) : 0;
    b->base = outer->base;
    b->orig = NULL;
    b->base_n64 = outer->base_n64;
    b->len = outer->len;
    b->owns = 0;
    b->is16 = 0;
    if (b->n64 != 0 && b->base != NULL && b->n64 >= b->base_n64 && b->n64 - b->base_n64 <= b->len)
        *slot = b->base + (b->n64 - b->base_n64);
}

/* the member's word after the call: its pointer's offset into the buffer */
static inline void dfl_restore(DflBind *b)
{
    u8 *p = (u8 *)*b->slot;

    if (b->base && p >= b->base && p <= b->base + b->len)
        *b->slot = nat_map_host(b->base_n64 + (u32)(p - b->base));
    else if (p == NULL)
        *b->slot = NULL;
}

/* write an owned buffer back to the state of the case (after every member that points into it was restored): only the bytes / halfwords the call changed */
static inline void dfl_flush(DflBind *b)
{
    u32 i;

    if (b->owns && b->base) {
        if (b->is16) {
            for (i = 0; i < b->len / 2; i++)
                if (((u16 *)b->base)[i] != ((u16 *)b->orig)[i]) {
                    nt_wr16(b->base_n64 + 2 * i, ((u16 *)b->base)[i]); }
        } else {
            for (i = 0; i < b->len; i++)
                if (b->base[i] != b->orig[i]) {
                    nt_wr8(b->base_n64 + i, b->base[i]); }
        }
        free(b->base);
        free(b->orig);
    }
}

#endif
