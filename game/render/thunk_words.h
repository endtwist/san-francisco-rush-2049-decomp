/*
 * thunk_words.h -- glue for the thunks of game/render: a run of image words that has no typed native home as one object.
 *
 * Some arguments of the converted functions are buffers of words (a fixed-point matrix the renderer will read, a vector in a
 * resource record) that the native state holds as separate placeholder members: the members of one buffer are not contiguous
 * host memory. The function takes an ordinary `T *` / `u32 *`; the thunk gives it a contiguous copy of the words, read through the
 * state (nat_peek_u32; a word of the caller's emulated frame through its cell), and writes the words the function changed back the
 * same way (nat_poke_u32). The function itself never sees an address or the image.
 */
#ifndef THUNK_WORDS_H
#define THUNK_WORDS_H
#include "pp_rt.h"
#include "native/nat.h"

#define THUNK_WORDS_MAX 64

typedef struct ThunkWords {
    u32 n64;
    u32 n;
    u32 w[THUNK_WORDS_MAX];
    u32 orig[THUNK_WORDS_MAX];
} ThunkWords;

static inline int thunk_words_on_stack(u32 n64) { return (n64 & 0x1FFFFFFFu) >= 0x800000u; }

static inline void *thunk_words_load(ThunkWords *t, u32 n64, u32 n)
{
    u32 i;

    t->n64 = n64;
    t->n = n;
    for (i = 0; i < n && i < THUNK_WORDS_MAX; i++)
        t->w[i] = t->orig[i] = thunk_words_on_stack(n64) ? *nat_cell(n64 + 4 * i) : nat_peek_u32(n64 + 4 * i);
    return t->w;
}

static inline void thunk_words_store(const ThunkWords *t)
{
    u32 i;

    for (i = 0; i < t->n && i < THUNK_WORDS_MAX; i++) {
        if (t->w[i] == t->orig[i])
            continue;
        if (thunk_words_on_stack(t->n64))
            *nat_cell(t->n64 + 4 * i) = t->w[i];
        else
            nat_poke_u32(t->n64 + 4 * i, t->w[i]);
    }
}

#endif
