/*
 * nat_memcpy -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The source and destination bytes are read through the address accessors into buffers registered in the address map (either may run across the end
 * of a member into the next global or the bytes no member holds, and the ranges may overlap: the original copies image bytes front to back, so an
 * overlapping copy repeats bytes); an overlapping call runs on one buffer holding both ranges. The changed bytes go back through the accessors.
 */
#include "native/types.h"
#include "native/nat_nb.h"

void *nat_memcpy(void *dst, const void *src, u32 n);

static PPRet dc_thunk_nat_memcpy(const PPArg *a)
{
    PPRet r;
    u32 dst = a[0].v.i, src = a[1].v.i, n = a[2].v.i;
    u32 lo = dst < src ? dst : src, hi = (dst < src ? src : dst) + n;
    u8 *orig, *dbuf, *sbuf;

    memset(&r, 0, sizeof r);
    if (dst - src < n || src - dst < n) {        /* the ranges overlap: one buffer, so the byte-by-byte copy sees its own writes */
        u8 *span = nb_load(lo, hi - lo, &orig);

        nat_memcpy(span + (dst - lo), span + (src - lo), n);
        nb_unregister(span);
        nb_store(lo, span, orig, hi - lo);
        nb_free(span);
        free(orig);
    } else {
        dbuf = nb_load(dst, n, &orig);
        sbuf = nb_load(src, n, NULL);
        nat_memcpy(dbuf, sbuf, n);
        nb_unregister(dbuf);
        nb_unregister(sbuf);
        nb_store(dst, dbuf, orig, n);
        nb_free(dbuf);
        nb_free(sbuf);
        free(orig);
    }
    r.i = dst;
    return r;
}
const PPPortInfo dc_info_nat_memcpy = { "memcpy", 0x80007C68u, "iii", 'i', 32, dc_thunk_nat_memcpy, 'g' };
