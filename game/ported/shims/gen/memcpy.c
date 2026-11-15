/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : memcpy   (libc memcpy (byte loop))
 *   ROM addr : 0x80007C68   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_8800.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

u32 pp_memcpy(u32 s1, u32 s2, u32 n);

/* memcpy @ 0x80007C68: mechanically ported by port.py */
u32 pp_memcpy(u32 s1, u32 s2, u32 n)
{
    {
        u32 su1 = (u32)(((u32)(s1)));
        u32 su2 = (u32)(((u32)(s2)));
        while ((n > ((u32)(0))))
            {
                pp_st_u8(su1, pp_ld_u8(su2));
                (su1++);
                (su2++);
                (n--);
            }
        return ((u32)(s1));
    }
}

PPRet pp_thunk_memcpy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_memcpy((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_memcpy = { "memcpy", 0x80007C68u, "iii", 'i', 32, pp_thunk_memcpy, 'g' };
