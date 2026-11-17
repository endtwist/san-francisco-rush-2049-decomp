/* GENERATED FILE — build output of game/runtime/shims/gen_shims.py. DO NOT EDIT.
 *   function : memchr   (libc memchr (callee of fcvt))
 *   ROM addr : 0x80002730   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_3330.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

u32 pp_memchr(u32 src, u32 c, s32 count);

/* memchr @ 0x80002730: mechanically ported by port.py */
u32 pp_memchr(u32 src, u32 c, s32 count)
{
    {
        u32 p = src;
        while (count--)
            {
                if (pp_ld_u8(p) == c)
                    return p;
                p++;
            }
        return 0;
    }
}

PPRet pp_thunk_memchr(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_memchr(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_memchr = { "memchr", 0x80002730u, "iii", 'i', 32, pp_thunk_memchr, 'g' };
