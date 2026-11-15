/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F7644
 *   ROM addr : 0x800F7644   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F7644.c (byte-matched; lock src/blob/func_800F7644.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F7644.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800F7644(s32 idx);

/* func_800F7644 @ 0x800F7644: mechanically ported by port.py */
s32 pp_func_800F7644(s32 idx)
{
    {
        s32 r = (s32)(0);
        s32 i;
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
            {
                if (pp_ld_s8((((0x80150DD8u + (u32)(i) * 19u) + 0 /*.b*/) + (u32)(idx) * 1u)))
                    (r = (s32)(1));
            }
        return r;
    }
}

PPRet pp_thunk_func_800F7644(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800F7644((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F7644 = { "func_800F7644", 0x800F7644u, "i", 'i', 32, pp_thunk_func_800F7644, 'g' };
