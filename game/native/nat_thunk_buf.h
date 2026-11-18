/*
 * nat_thunk_buf.h -- thunk-side helpers of the native conversion for a function that works on a plain array of words that a
 * caller owns: a 3x3 matrix, a vector, a quaternion, a table of floats.
 *
 * The converted function itself takes ordinary typed pointers (f32 (*m)[3], const f32 *v); the registry thunk is the only place
 * that sees an N64 address. It cannot hand the function a pointer into the native state, because the native members that
 * hold the words of one array need not be adjacent in the host struct. Instead the thunk reads the words with
 * nat_words_get into a local array, runs the function on the local array, and writes back the words that changed with
 * nat_words_put. A word of the emulated stack (a caller's frame) is read and written through its cell, any other word through
 * the member that holds it (nat_peek_u32 / nat_poke_u32).
 *
 * This file is never used by the function bodies and goes away with the thunks at the switch.
 */
#ifndef NAT_THUNK_BUF_H
#define NAT_THUNK_BUF_H
#include <string.h>
#include "pp_rt.h"
#include "native/nat.h"

#define NAT_THUNK_BUF_WORDS 64u

static inline int nat_thunk_is_stack(u32 n64) { return (n64 & 0x1FFFFFFFu) >= 0x800000u; }

/* nwords words (as the game reads a u32) from N64 address n64 into dst */
static inline void nat_words_get(u32 n64, void *dst, unsigned nwords)
{
    u32 w[NAT_THUNK_BUF_WORDS];
    unsigned i;
    if (nwords > NAT_THUNK_BUF_WORDS)
        pp_fault("nat_words_get: buffer too long", nwords);
    for (i = 0; i < nwords; i++)
        w[i] = nat_thunk_is_stack(n64) ? *nat_cell(n64 + i * 4u) : nat_peek_u32(n64 + i * 4u);
    memcpy(dst, w, nwords * 4u);
}

/* write back the words of src that differ from before (the copy nat_words_get made) */
static inline void nat_words_put(u32 n64, const void *src, const void *before, unsigned nwords)
{
    const u32 *s = (const u32 *)src;
    const u32 *b = (const u32 *)before;
    unsigned i;
    for (i = 0; i < nwords; i++) {
        if (s[i] == b[i])
            continue;
        if (nat_thunk_is_stack(n64))
            *nat_cell(n64 + i * 4u) = s[i];
        else
            nat_poke_u32(n64 + i * 4u, s[i]);
    }
}
#endif
