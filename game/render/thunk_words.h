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

/*
 * A byte buffer (a display list, a block of vertex records) as the converted function sees it: big-endian bytes, as the loaders keep
 * display lists. thunk_bytes_load reads `n` bytes (a multiple of 4) at the N64 address through the state; thunk_bytes_store writes
 * the words that changed back. thunk_dl_load reads display-list commands (8 bytes) up to and including the first one whose opcode
 * ends the walk (0xDF; with stop_at_image also 0xFD), at most `maxcmds` of them, and `slack` more commands after it.
 */
#include <stdlib.h>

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

/*
 * An array of records the model has no struct for (the resource loaders own such arrays in the end state and register them with
 * nat_foreign_add, elem_n64 / elem_host describing the N64 and the native record size). The thunk does what the loader does: it reads
 * `count` records of `n64_size` bytes at the N64 address, turns each into the native record with `fill`, registers the array, and after the
 * call removes it and writes the records back with `spill` (only the words that changed). The function reaches a record with
 * nat_map_host(array base) + index, never by address arithmetic.
 */
typedef void (*ThunkFill)(void *host, const u8 *be);
typedef void (*ThunkSpill)(u8 *be, const void *host);

typedef struct ThunkArray {
    ThunkBytes bytes;
    u32 count, n64_size, host_size;
    u8 *host;
    ThunkSpill spill;
} ThunkArray;

static inline void *thunk_array_load(ThunkArray *t, u32 n64, u32 count, u32 n64_size, u32 host_size, ThunkFill fill, ThunkSpill spill)
{
    u32 i;

    t->count = count;
    t->n64_size = n64_size;
    t->host_size = host_size;
    t->spill = spill;
    thunk_bytes_load(&t->bytes, n64, count * n64_size);
    t->host = calloc(count ? count : 1, host_size);
    for (i = 0; i < count; i++)
        fill(t->host + (size_t)i * host_size, t->bytes.buf + (size_t)i * n64_size);
    nat_foreign_add(n64, count * n64_size, t->host, count * host_size, n64_size, host_size, "thunk array");
    return t->host;
}

static inline void thunk_array_store(ThunkArray *t)
{
    u32 i;

    nat_foreign_remove(t->host);
    for (i = 0; i < t->count; i++)
        t->spill(t->bytes.buf + (size_t)i * t->n64_size, t->host + (size_t)i * t->host_size);
    free(t->host);
    thunk_bytes_store(&t->bytes);
}

#endif
