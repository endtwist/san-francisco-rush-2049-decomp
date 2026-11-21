/*
 * nat_buf.h -- byte windows for the diffcheck thunks of converted functions that take a pointer to bytes (a string, a buffer).
 *
 * A converted function works on an ordinary `u8 *` that points into one contiguous C object. The native state model keeps the
 * bytes of the game's buffers as members of several globals (the access trace names only the bytes some port touched), so a
 * pointer taken from nat_ptr() is not an array the function can walk. The thunk of such a function therefore copies the bytes
 * the call can reach into a contiguous window, calls the native function on the window, and writes the bytes the call changed
 * back to the native state. The function itself knows nothing of addresses; in the end state its callers hold real arrays.
 *
 *   NatWin w;  u8 *p = nat_win_open(&w, n64, len);   the `len` bytes at N64 address n64 (zero-padded: the tail of a window is a
 *                                                    terminator for the string loops)
 *   ...call...
 *   nat_win_close(&w);                                writes every changed byte back
 *   nat_win2_open(&w, a, la, b, lb, &pa, &pb)         two pointers; one shared window when their ranges overlap
 *
 * A byte of RDRAM is read with nat_peek_u32 and written with nat_poke_u32 (the member that holds it); a byte of the emulated stack
 * (N64 address at or above 0x80800000) goes through nat_cell, the word cell of the caller's frame.
 */
#ifndef NAT_BUF_H
#define NAT_BUF_H
#include <stdlib.h>
#include <string.h>
#include "pp_rt.h"
#include "native/nat.h"

#define NAT_WIN 1024u       /* the bytes a string call can reach: a window of this many bytes */
#define NAT_WIN_PAD 8u

static inline int nat_is_stack(u32 n64)
{
    return (n64 & 0x1FFFFFFFu) >= 0x800000u;
}

static inline u32 nat_word_get(u32 n64)
{
    return nat_is_stack(n64) ? *nat_cell(n64) : nat_peek_u32(n64);
}

static inline void nat_word_set(u32 n64, u32 v)
{
    if (nat_is_stack(n64)) {
        *nat_cell(n64) = v;
    } else {
        nat_poke_u32(n64, v);
    }
}

typedef struct NatWin {
    u32 base;
    u32 len;
    u8 *p;
    u8 *orig;
} NatWin;

static inline u8 *nat_win_open(NatWin *w, u32 n64, u32 len)
{
    u32 i;

    w->base = n64;
    w->len = len;
    w->p = (u8 *)calloc(1, len + NAT_WIN_PAD);
    w->orig = (u8 *)calloc(1, len + NAT_WIN_PAD);
    for (i = 0; i < len; i++) {
        u32 a = n64 + i;
        u32 word = nat_word_get(a & ~3u);
        w->p[i] = (u8)(word >> (24 - 8 * (a & 3u)));
    }
    memcpy(w->orig, w->p, len);
    return w->p;
}

static inline void nat_win_close(NatWin *w)
{
    u32 i;

    for (i = 0; i < w->len; i++) {
        if (w->p[i] != w->orig[i]) {
            u32 a = w->base + i;
            u32 sh = 24 - 8 * (a & 3u);
            u32 word = nat_word_get(a & ~3u);
            word = (word & ~(0xFFu << sh)) | ((u32)w->p[i] << sh);
            nat_word_set(a & ~3u, word);
        }
    }
    free(w->p);
    free(w->orig);
    w->p = w->orig = NULL;
}

/* two pointers a and b, each with its own length: one window over both when the ranges overlap, else two windows (w[0], w[1]) */
typedef struct NatWin2 {
    NatWin w[2];
    int shared;
} NatWin2;

static inline void nat_win2_open(NatWin2 *x, u32 a, u32 la, u32 b, u32 lb, u8 **pa, u8 **pb)
{
    u32 lo = a < b ? a : b;
    u32 ea = a + la, eb = b + lb;
    u32 hi = ea > eb ? ea : eb;

    x->shared = (a < eb && b < ea);
    if (x->shared) {
        u8 *p = nat_win_open(&x->w[0], lo, hi - lo);
        *pa = p + (a - lo);
        *pb = p + (b - lo);
    } else {
        *pa = nat_win_open(&x->w[0], a, la);
        *pb = nat_win_open(&x->w[1], b, lb);
    }
}

static inline void nat_win2_close(NatWin2 *x)
{
    nat_win_close(&x->w[0]);
    if (!x->shared) {
        nat_win_close(&x->w[1]);
    }
}

/* The converted function passes a pointer to a callee that still takes an N64 address (a callee that is not converted yet): the window (or a
 * local buffer) must then map back to an address. nat_win_map registers an open window at its N64 address for the duration of the call
 * (nat_map_n64 of a pointer into it gives the address); nat_win_unmap removes it. nat_local_addr gives a local buffer a pseudo address in the
 * emulated stack range (any address there is accepted as "a stack address" by the harness) until nat_local_release. */
static inline void nat_win_map(NatWin *w)
{
    nat_foreign_add(w->base, w->len, w->p, w->len, 0, 0, "window");
}

static inline void nat_win_unmap(NatWin *w)
{
    nat_foreign_remove(w->p);
}

static inline u32 nat_local_addr(void *p, u32 size)
{
    u32 n64 = nat_local_slot(size);        /* each live local gets its own pseudo address (a callee's effect is applied to the one it was given) */

    nat_foreign_add(n64, size, p, size, 0, 0, "local");
    return n64;
}

/* A local byte array (a name key, a string buffer) handed to a callee that takes an N64 address: the run holds the bytes in N64 order, so a callee that copies it
 * a word at a time (strncpy) and one that reads it a byte at a time agree. (nat_local_addr is for structs and arrays of words: their aligned words are host values.) */
static inline u32 nat_local_bytes(void *p, u32 size)
{
    u32 n64 = nat_local_slot(size);

    nat_foreign_add(n64, size, p, size, 0, 0, "local bytes");
    return n64;
}

/* A local array of a converted function that the original kept in its emulated frame (PP_FRAME(_fp, frame_size); the array at _fp + off) and
 * passes to a callee that still takes an N64 address. The local gets the address the original's frame slot had (the harness's stack pointer
 * at entry, so the arguments of the replayed callee calls are the recorded ones), and the callee's recorded writes into that frame land in it
 * (nat_patch_words on a foreign byte run). Thunk-side glue: it goes with the callees' direct calls at the switch. */
static inline u32 nat_frame_local(void *p, u32 size, u32 frame_size, u32 off)
{
    u32 n64 = ((pp_sp - frame_size) & ~7u) + off;

    nat_foreign_add(n64, size, p, size, 0, 0, "frame local");
    return n64;
}

static inline void nat_local_release(void *p)
{
    nat_foreign_remove(p);
}

#endif
