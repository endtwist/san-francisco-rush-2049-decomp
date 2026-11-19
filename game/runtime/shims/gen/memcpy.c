/*
 * memcpy — C library memcpy.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80007C68.
 *
 * ROM: 0x80007C68  memcpy (libc)
 * Native: two byte pointers; the thunk copies the bytes into buffers (nat_buf.h), one shared buffer when the ranges overlap, and writes the changed bytes back.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

u8 *pp_memcpy(u8 *s1, const u8 *s2, u32 n);

/* Copies n bytes from s2 to s1 one byte at a time, front to back (so an overlapping copy to a higher address repeats bytes); returns s1. */
u8 *pp_memcpy(u8 *s1, const u8 *s2, u32 n)
{
    u8 *su1 = s1;
    const u8 *su2 = s2;
    while (n > 0) {
        *su1 = *su2;
        su1++;
        su2++;
        n--;
    }
    return s1;
}

PPRet pp_thunk_memcpy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 dst = a[0].v.i, src = a[1].v.i, n = a[2].v.i;
    u32 lo = dst < src ? dst : src, hi = (dst < src ? src : dst) + n;
    u8 *orig, *dbuf, *sbuf;
    if (dst - src < n || src - dst < n) {        /* the ranges overlap: one buffer, so the byte-by-byte copy sees its own writes */
        u8 *span = nb_load(lo, hi - lo, &orig);
        pp_memcpy(span + (dst - lo), span + (src - lo), n);
        nb_store(lo, span, orig, hi - lo);
        nb_free(span); free(orig);
    } else {
        dbuf = nb_load(dst, n, &orig);
        sbuf = nb_load(src, n, NULL);
        pp_memcpy(dbuf, sbuf, n);
        nb_store(dst, dbuf, orig, n);
        nb_free(dbuf); nb_free(sbuf); free(orig);
    }
    r.i = dst;
    return r;
}
const PPPortInfo pp_info_memcpy = { "memcpy", 0x80007C68u, "iii", 'i', 32, pp_thunk_memcpy, 'g' };
