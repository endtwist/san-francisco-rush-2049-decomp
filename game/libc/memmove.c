/*
 * memmove — overlap-safe byte copy.
 *
 * Copies n bytes and returns dst. The original copies backwards when the destination overlaps
 * the end of the source and forwards otherwise, in 4-byte words when both pointers
 * are word aligned; that is the C library's memmove.
 *
 * ROM: 0x800A47C0 (252 bytes)
 */
#include <string.h>
#include "native/types.h"

void *libc_memmove(void *dst, const void *src, u32 n);

void *libc_memmove(void *dst, const void *src, u32 n)
{
    return memmove(dst, src, n);
}
