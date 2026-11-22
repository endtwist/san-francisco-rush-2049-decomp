/*
 * memmove — C library memmove.
 *
 * Copies n bytes and returns dst. It copies backwards when the destination overlaps
 * the end of the source and forwards otherwise, in 4-byte words when both pointers
 * are word aligned and byte by byte for the rest.
 *
 * ROM: 0x800A47C0 (252 bytes)
 */
#include <stdlib.h>
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"

void *pp_memmove(void *dst, const void *src, u32 n);

/* memmove @ 0x800A47C0: the game's copy (backwards when the destination overlaps the end of the source, forwards otherwise,
 * in words when both are aligned) is the C library's overlap-safe copy of n bytes; it returns dst. */
void *pp_memmove(void *dst, const void *src, u32 n)
{
    return memmove(dst, src, n);
}
