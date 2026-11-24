/*
 * thunk_words.h -- byte windows on display lists and vertex blocks that are stored as words of the loaded image.
 *
 * A display list stays a byte command buffer of big-endian words (output for the GPU, not game state), and the lists and vertex blocks the
 * loaders hand over are held as the words of the loaded data, not as one host buffer. The functions that walk them take an ordinary `u8 *`;
 * the entry points that are given the address of such a block (dl_vtx_records_mark_at, tex_dl_scroll_at, tex_anim_init, res_slot_fixup) copy
 * it into a window with thunk_bytes_load, call the function on the window and write the words that changed back with thunk_bytes_store.
 * thunk_dl_load reads display-list commands (8 bytes) up to and including the first one whose opcode ends the walk (0xDF; with stop_at_image
 * also 0xFD), at most `maxcmds` of them, and `slack` more commands after it.
 */
#ifndef THUNK_WORDS_H
#define THUNK_WORDS_H
#include "native/nat.h"
#include <stdlib.h>

static inline int thunk_words_on_stack(u32 n64) { return (n64 & 0x1FFFFFFFu) >= 0x800000u; }

typedef struct ThunkBytes {
    u32 n64;
    u32 n;
    u8 *buf;
    u8 *orig;
} ThunkBytes;

static inline u32 thunk_bytes_word(u32 n64) { return thunk_words_on_stack(n64) ? *nat_cell(n64) : nat_peek_u32(n64); }

static inline u8 *thunk_bytes_load(ThunkBytes *t, u32 n64, u32 n)
{
    u32 i;

    t->n64 = n64;
    t->n = n;
    t->buf = malloc(n ? n : 4);
    t->orig = malloc(n ? n : 4);
    for (i = 0; i + 4 <= n; i += 4) {
        u32 w = thunk_bytes_word(n64 + i);

        t->buf[i] = (u8)(w >> 24);
        t->buf[i + 1] = (u8)(w >> 16);
        t->buf[i + 2] = (u8)(w >> 8);
        t->buf[i + 3] = (u8)w;
    }
    for (i = 0; i < n; i++)
        t->orig[i] = t->buf[i];
    return t->buf;
}

static inline u8 *thunk_dl_load(ThunkBytes *t, u32 n64, u32 maxcmds, int stop_at_image, u32 slack)
{
    u32 k, n = 0;

    for (k = 0; k < maxcmds; k++) {
        u32 op = thunk_bytes_word(n64 + 8 * k) >> 24;

        n = k + 1;
        if (op == 0xDF || (stop_at_image && op == 0xFD))
            break;
    }
    return thunk_bytes_load(t, n64, 8 * (n + slack));
}

static inline void thunk_bytes_store(ThunkBytes *t)
{
    u32 i;

    for (i = 0; i + 4 <= t->n; i += 4) {
        if (t->buf[i] == t->orig[i] && t->buf[i + 1] == t->orig[i + 1] && t->buf[i + 2] == t->orig[i + 2] && t->buf[i + 3] == t->orig[i + 3])
            continue;
        {
            u32 w = ((u32)t->buf[i] << 24) | ((u32)t->buf[i + 1] << 16) | ((u32)t->buf[i + 2] << 8) | t->buf[i + 3];

            if (thunk_words_on_stack(t->n64))
                *nat_cell(t->n64 + i) = w;
            else
                nat_poke_u32(t->n64 + i, w);
        }
    }
    free(t->buf);
    free(t->orig);
}

#endif
