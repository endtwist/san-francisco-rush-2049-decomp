/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80096B00
 *   ROM addr : 0x80096B00   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80096B00.c (byte-matched; lock src/blob/func_80096B00.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80096B00.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_80096B00(u32 h, s32 arg1);

/* func_80096B00 @ 0x80096B00: mechanically ported by port.py */
u32 pp_func_80096B00(u32 h, s32 arg1)
{
    {
        s32 i;
        if ((h == ((u32)(0))))
            {
                return ((u32)(0));
            }
        for ((i = (s32)(0)); (i < pp_ld_s32((h + 4 /*.count*/))); (i++))
            {
                if ((pp_ld_s32(((pp_ld_u32((h + 8 /*.tbl*/)) + (u32)(i) * 12u) + 0 /*.key*/)) == arg1))
                    {
                        return ((u32)((pp_ld_u32((h + 8 /*.tbl*/)) + (u32)(i) * 12u)));
                    }
            }
        return ((u32)(0));
    }
}

PPRet pp_thunk_func_80096B00(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_80096B00((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_80096B00 = { "func_80096B00", 0x80096B00u, "ii", 'i', 32, pp_thunk_func_80096B00, 'g' };
