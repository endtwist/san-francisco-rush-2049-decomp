/*
 * memcpy — C library memcpy.
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x80007C68: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 *
 * ROM: 0x80007C68  memcpy (libc)
 * Native: two byte pointers; the thunk copies the bytes into buffers (nat_nb.h), one shared buffer when the ranges overlap, and writes the changed bytes back.
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

PPRet pp_thunk_memcpy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 dst = a[0].v.i, src = a[1].v.i, n = a[2].v.i;
    u32 lo = dst < src ? dst : src, hi = (dst < src ? src : dst) + n;
    u8 *orig, *dbuf, *sbuf;
    if (dst - src < n || src - dst < n) {        /* the ranges overlap: one buffer, so the byte-by-byte copy sees its own writes */
        u8 *span = nb_load(lo, hi - lo, &orig);
        nat_memcpy(span + (dst - lo), span + (src - lo), n);
        nb_unregister(span);
        nb_store(lo, span, orig, hi - lo);
        nb_free(span); free(orig);
    } else {
        dbuf = nb_load(dst, n, &orig);
        sbuf = nb_load(src, n, NULL);
        nat_memcpy(dbuf, sbuf, n);
        nb_unregister(dbuf);
        nb_unregister(sbuf);
        nb_store(dst, dbuf, orig, n);
        nb_free(dbuf); nb_free(sbuf); free(orig);
    }
    r.i = dst;
    return r;
}
const PPPortInfo pp_info_memcpy = { "memcpy", 0x80007C68u, "iii", 'i', 32, pp_thunk_memcpy, 'g' };
