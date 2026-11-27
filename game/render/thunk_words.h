/*
 * thunk_words.h -- display lists and vertex blocks named by an address word, as their bytes in place.
 *
 * A display list stays a byte command buffer of big-endian words (output for the GPU, not game state). The entry points that are given the
 * address word of such a block (dl_vtx_records_mark_at, tex_anim_init, res_slot_fixup, dl_view.h) open it with thunk_bytes_load /
 * thunk_dl_load: the bytes the word names, in place (gfx_bytes_at, nat_gbi.h), which the function reads and writes directly;
 * thunk_bytes_store closes the window (the bytes are already where they belong).
 * thunk_dl_load takes the display-list commands (8 bytes) up to and including the first one whose opcode ends the walk (0xDF; with
 * stop_at_image also 0xFD), at most `maxcmds` of them, and `slack` more commands after it.
 */
#ifndef THUNK_WORDS_H
#define THUNK_WORDS_H
#include "native/types.h"
#include "native/nat_gbi.h"

typedef struct ThunkBytes {
    u32 n64;    /* the address word the window was opened at */
    u32 n;
    u8 *buf;    /* the bytes in place */
} ThunkBytes;

static inline u8 *thunk_bytes_load(ThunkBytes *t, u32 n64, u32 n)
{
    t->n64 = n64;
    t->n = n;
    t->buf = gfx_bytes_at(n64, n);
    return t->buf;
}

static inline u8 *thunk_dl_load(ThunkBytes *t, u32 n64, u32 maxcmds, int stop_at_image, u32 slack)
{
    u32 k, n = 0;

    for (k = 0; k < maxcmds; k++) {
        u32 op = gfx_bytes_at(n64 + 8 * k, 8)[0];

        n = k + 1;
        if (op == 0xDF || (stop_at_image && op == 0xFD))
            break;
    }
    return thunk_bytes_load(t, n64, 8 * (n + slack));
}

static inline void thunk_bytes_store(ThunkBytes *t)
{
    t->buf = NULL;
}

#endif
