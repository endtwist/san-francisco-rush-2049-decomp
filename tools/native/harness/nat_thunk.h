/*
 * nat_thunk.h -- helpers of the diffcheck thunks (pp_thunk_*) for arguments that point at bytes the native state keeps as wider
 * members. Not used by the converted functions themselves.
 *
 * nat_bytes_view(n64, len) gives a native `const u8 *` for `len` bytes at an N64 address: the bytes as the game reads them one by
 * one (big-endian order, whatever width the model's members have there), registered in the address map as a foreign byte run, so
 * nat_map_n64 of the pointer (or of a pointer into it) gives the N64 address back. The view is read-only: the bytes leave the
 * global blocks for the rest of the call, so nothing the function does to the view reaches the exported image.
 * In the end state such data is a native array (a loader's colour table, an NlRoad* array) and the function gets a pointer to it.
 */
#ifndef NAT_THUNK_H
#define NAT_THUNK_H
#include <stdlib.h>
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"

static inline const u8 *nat_bytes_view(u32 n64, u32 len)
{
    u8 *buf;
    u32 i;

    if (n64 == 0)
        return NULL;
    if (nat_is_attached() && (buf = nat_residue(n64, len)) != NULL)     /* the switch: the bytes are the residue, no copy */
        return buf;
    buf = (u8 *)malloc(len ? len : 1);
    for (i = 0; i < len; i++) {
        u32 a = n64 + i;
        u32 w = (a & 0x1FFFFFFFu) >= NAT_RDRAM_BYTES ? *nat_cell(a & ~3u)       /* a word of the caller's emulated frame */
                                                    : nat_peek_u32(a & ~3u);
        buf[i] = (u8)(w >> (24 - 8 * (a & 3)));
    }
    nat_foreign_add(n64, len, buf, len, 0, 0, "thunk byte view");
    return buf;
}

/* ---- reading and writing through an N64 address, for pointer arguments the function only reads or writes through (a caller's
 * local, an out parameter, a vector): the thunk reads the value into a local, passes the local's address, and writes the result
 * back. A word of the caller's emulated frame is a cell (nat_cell), anything else the native state (nat_peek_u32 / nat_poke_u32).
 * Sub-word values sit in the word as the game reads them (big-endian: the halfword at +0 is the high half). */
#define NT_IS_STACK(a) (((a) & 0x1FFFFFFFu) >= NAT_RDRAM_BYTES)
static inline u32 nt_rd32(u32 a) { return NT_IS_STACK(a) ? *nat_cell(a) : nat_peek_u32(a); }
static inline void nt_wr32(u32 a, u32 v) { if (NT_IS_STACK(a)) *nat_cell(a) = v; else nat_poke_u32(a, v); }
static inline u16 nt_rd16(u32 a) { return (u16)(nt_rd32(a & ~3u) >> (16 - 8 * (a & 2))); }
static inline u8 nt_rd8(u32 a) { return (u8)(nt_rd32(a & ~3u) >> (24 - 8 * (a & 3))); }
static inline void nt_wr16(u32 a, u16 v)
{
    u32 sh = 16 - 8 * (a & 2), w = nt_rd32(a & ~3u);
    nt_wr32(a & ~3u, (w & ~(0xFFFFu << sh)) | ((u32)v << sh));
}
static inline void nt_wr8(u32 a, u8 v)
{
    u32 sh = 24 - 8 * (a & 3), w = nt_rd32(a & ~3u);
    nt_wr32(a & ~3u, (w & ~(0xFFu << sh)) | ((u32)v << sh));
}
static inline f32 nt_rdf(u32 a) { u32 w = nt_rd32(a); f32 f; memcpy(&f, &w, 4); return f; }
static inline void nt_wrf(u32 a, f32 f) { u32 w; memcpy(&w, &f, 4); nt_wr32(a, w); }

#endif
