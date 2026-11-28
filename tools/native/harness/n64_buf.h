/*
 * n64_buf.h -- byte windows for the diffcheck thunks of converted functions that take a pointer to bytes (a string, a buffer).
 *
 * A converted function works on an ordinary `u8 *` that points into one contiguous C object. The native state model keeps the
 * bytes of the game's buffers as members of several globals (the access trace names only the bytes some port touched), so a
 * pointer taken from n64_ptr() is not an array the function can walk. The thunk of such a function therefore copies the bytes
 * the call can reach into a contiguous window, calls the native function on the window, and writes the bytes the call changed
 * back to the native state. The function itself knows nothing of addresses; in the end state its callers hold real arrays.
 *
 *   N64Win w;  u8 *p = n64_win_open(&w, n64, len);   the `len` bytes at N64 address n64 (zero-padded: the tail of a window is a
 *                                                    terminator for the string loops)
 *   ...call...
 *   n64_win_close(&w);                                writes every changed byte back
 *
 * A byte of RDRAM is read with n64_peek_u32 and written with n64_poke_u32 (the member that holds it); a byte of the emulated stack
 * (an N64 address in the caller-frame range) goes through n64_cell, the word cell of the caller's frame.
 */
#ifndef N64_BUF_H
#define N64_BUF_H
#include <stdlib.h>
#include <string.h>
#include "pp_rt.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"

#define N64_WIN 1024u       /* the bytes a string call can reach: a window of this many bytes */
#define N64_WIN_PAD 8u

static inline int n64_is_stack(u32 n64)
{
    return (n64 & 0x1FFFFFFFu) >= 0x800000u;
}

static inline u32 n64_word_get(u32 n64)
{
    return n64_is_stack(n64) ? *n64_cell(n64) : n64_peek_u32(n64);
}

static inline void n64_word_set(u32 n64, u32 v)
{
    if (n64_is_stack(n64)) {
        *n64_cell(n64) = v;
    } else {
        n64_poke_u32(n64, v);
    }
}

typedef struct N64Win {
    u32 base;
    u32 len;
    u8 *p;
    u8 *orig;
} N64Win;

static inline u8 *n64_win_open(N64Win *w, u32 n64, u32 len)
{
    u32 i;

    w->base = n64;
    w->len = len;
    w->p = (u8 *)calloc(1, len + N64_WIN_PAD);
    w->orig = (u8 *)calloc(1, len + N64_WIN_PAD);
    for (i = 0; i < len; i++) {
        u32 a = n64 + i;
        u32 word = n64_word_get(a & ~3u);
        w->p[i] = (u8)(word >> (24 - 8 * (a & 3u)));
    }
    memcpy(w->orig, w->p, len);
    return w->p;
}

static inline void n64_win_close(N64Win *w)
{
    u32 i;

    for (i = 0; i < w->len; i++) {
        if (w->p[i] != w->orig[i]) {
            u32 a = w->base + i;
            u32 sh = 24 - 8 * (a & 3u);
            u32 word = n64_word_get(a & ~3u);
            word = (word & ~(0xFFu << sh)) | ((u32)w->p[i] << sh);
            n64_word_set(a & ~3u, word);
        }
    }
    free(w->p);
    free(w->orig);
    w->p = w->orig = NULL;
}

/* The converted function passes a pointer to a callee that still takes an N64 address (a callee that is not converted yet): the window (or a
 * local buffer) must then map back to an address. n64_win_map registers an open window at its N64 address for the duration of the call
 * (n64_map of a pointer into it gives the address; foreign_remove of the window's bytes ends it). n64_local_addr gives a local buffer a pseudo
 * address in the emulated stack range (any address there is accepted as "a stack address" by the harness) until foreign_remove of the buffer. */
static inline void n64_win_map(N64Win *w)
{
    foreign_add(w->base, w->len, w->p, w->len, 0, 0, "window");
}

static inline u32 n64_local_addr(void *p, u32 size)
{
    u32 n64 = n64_local_slot(size);        /* each live local gets its own pseudo address (a callee's effect is applied to the one it was given) */

    foreign_add(n64, size, p, size, 0, 0, "local");
    return n64;
}

#endif
