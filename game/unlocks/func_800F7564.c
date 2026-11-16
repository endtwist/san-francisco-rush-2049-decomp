/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F7564
 *   ROM addr : 0x800F7564   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F7564.c (byte-matched; lock src/blob/func_800F7564.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F7564.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800F7564(s32 field);

/* func_800F7564 @ 0x800F7564: mechanically ported by port.py */
s32 pp_func_800F7564(s32 field)
{
    {
        s32 found = (s32)(0);
        s32 i;
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
            {
                if (pp_ld_s8(((0x80150E88u + (u32)(i) * 4u) + (u32)(field) * 1u)))
                    {
                        (found = (s32)(1));
                    }
            }
        return found;
    }
}

PPRet pp_thunk_func_800F7564(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800F7564((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F7564 = { "func_800F7564", 0x800F7564u, "i", 'i', 32, pp_thunk_func_800F7564, 'g' };
