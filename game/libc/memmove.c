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

void *libc_memmove(void *dst, const void *src, u32 n);

/* memmove @ 0x800A47C0: the game's copy (backwards when the destination overlaps the end of the source, forwards otherwise,
 * in words when both are aligned) is the C library's overlap-safe copy of n bytes; it returns dst. */
void *libc_memmove(void *dst, const void *src, u32 n)
{
    return memmove(dst, src, n);
}

PPRet pp_thunk_memmove(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 d = a[0].v.i, s = a[1].v.i, n = a[2].v.i;
    u32 lo = d < s ? d : s, hi = (d > s ? d : s) + n;
    u8 *buf;
    if (n == 0) { r.i = d; return r; }
    buf = (u8 *)malloc(hi - lo);
    nat_bytes_in(buf, lo, hi - lo);          /* one buffer holds both ranges, so an overlap is the overlap of the original */
    libc_memmove(buf + (d - lo), buf + (s - lo), n);
    nat_bytes_out(buf + (d - lo), d, n);      /* only the destination changes */
    free(buf);
    r.i = d;
    return r;
}
const PPPortInfo pp_info_memmove = { "memmove", 0x800A47C0u, "iii", 'i', 32, pp_thunk_memmove, 'g' };
