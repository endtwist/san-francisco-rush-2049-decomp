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

static inline const u8 *nat_bytes_view(u32 n64, u32 len)
{
    u8 *buf;
    u32 i;

    if (n64 == 0)
        return NULL;
    buf = (u8 *)malloc(len ? len : 1);
    for (i = 0; i < len; i++) {
        u32 a = n64 + i;
        u32 w = nat_peek_u32(a & ~3u);
        buf[i] = (u8)(w >> (24 - 8 * (a & 3)));
    }
    nat_foreign_add(n64, len, buf, len, 0, 0, "thunk byte view");
    return buf;
}
#endif
