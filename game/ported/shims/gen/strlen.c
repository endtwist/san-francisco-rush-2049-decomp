/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : strlen   (libc strlen)
 *   ROM addr : 0x80007C40   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_8800.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

u32 pp_strlen(u32 str);

/* strlen @ 0x80007C40: mechanically ported by port.py */
u32 pp_strlen(u32 str)
{
    {
        u32 p;
        (p = (u32)(str));
        if ((((s32)(pp_ld_u8(((u32)(p))))) != 0))
            {
                do
                    {
                        (p++);
                    }
                while ((((s32)(pp_ld_u8(((u32)(p))))) != 0));
            }
        return ((u32)((((s32)((u32)(p) - (u32)(str)) / 1))));
    }
}

PPRet pp_thunk_strlen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_strlen((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_strlen = { "strlen", 0x80007C40u, "i", 'i', 32, pp_thunk_strlen, 'g' };
