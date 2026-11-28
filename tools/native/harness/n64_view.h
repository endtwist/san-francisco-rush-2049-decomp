/*
 * n64_view.h -- contiguous views of N64 words, for the thunks of converted functions (harness glue, not game code).
 *
 * A converted function takes real pointers to contiguous storage (f32 *, u8 *, a record). Under the differential harness the
 * words it would touch sit in the state module's members, in raw runs and in frame cells that are not one native object, so a
 * thunk cannot always hand it n64_ptr(addr) + index. n64_*_in copies n elements starting at the N64 address into a local
 * array (words as the game reads them), the function runs on the array, n64_*_out writes the changed elements back through
 * the same path n64_patch_words uses (members, objects, the image copy, frame cells). When the game itself passes real
 * pointers (after the switch) the thunk and this header are gone.
 */
#ifndef N64_VIEW_H
#define N64_VIEW_H
#include <string.h>
#include "pp_rt.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"

static inline int n64_view_is_stack(u32 n64) { return (n64 & 0x1FFFFFFFu) >= 0x800000u; }

static inline u32 n64_word_get(u32 n64)
{
    return n64_view_is_stack(n64) ? *n64_cell(n64) : n64_peek_u32(n64);
}

static inline void n64_word_put(u32 n64, u32 v)
{
    if (n64_view_is_stack(n64))
        *n64_cell(n64) = v;
    else
        n64_poke_u32(n64, v);
}

static inline void n64_u32_in(u32 *dst, u32 n64, u32 n) { for (u32 i = 0; i < n; i++) dst[i] = n64_word_get(n64 + 4 * i); }
static inline void n64_u32_out(const u32 *src, u32 n64, u32 n) { for (u32 i = 0; i < n; i++) n64_word_put(n64 + 4 * i, src[i]); }

static inline void n64_f32_in(f32 *dst, u32 n64, u32 n)
{
    for (u32 i = 0; i < n; i++) { u32 w = n64_word_get(n64 + 4 * i); memcpy(&dst[i], &w, 4); }
}
static inline void n64_f32_out(const f32 *src, u32 n64, u32 n)
{
    for (u32 i = 0; i < n; i++) { u32 w; memcpy(&w, &src[i], 4); n64_word_put(n64 + 4 * i, w); }
}

/* n bytes from any (also unaligned) address */
static inline void n64_bytes_in(u8 *dst, u32 n64, u32 n)
{
    for (u32 i = 0; i < n; i++) dst[i] = (u8)(n64_word_get((n64 + i) & ~3u) >> (24 - 8 * ((n64 + i) & 3)));
}
static inline void n64_bytes_out(const u8 *src, u32 n64, u32 n)
{
    for (u32 i = 0; i < n; i++) {
        u32 a = (n64 + i) & ~3u, sh = 24 - 8 * ((n64 + i) & 3);
        u32 w = n64_word_get(a);
        n64_word_put(a, (w & ~(0xFFu << sh)) | ((u32)src[i] << sh));
    }
}
#endif
