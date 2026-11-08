/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DDF28
 *   ROM addr : 0x800DDF28   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DDF28.c (byte-matched; lock src/blob/func_800DDF28.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DDF28.c (see docs/058). */
#include "pp_rt.h"

s8 pp_func_800DDF28(s32 arg0);

/* func_800DDF28 @ 0x800DDF28: mechanically ported by port.py */
s8 pp_func_800DDF28(s32 arg0)
{
    {
        if ((arg0 == (-1)))
            {
                if ((((s32)(pp_ld_s8(0x80149B64u))) == 0))
                    {
                        return ((s8)(0));
                    }
                if ((((s32)(pp_ld_s8(0x80149B65u))) == 0))
                    {
                        return ((s8)(0));
                    }
                if ((((s32)(pp_ld_s8(0x80149B66u))) == 0))
                    {
                        return ((s8)(0));
                    }
                if ((((s32)(pp_ld_s8(0x80149B67u))) == 0))
                    {
                        return ((s8)(0));
                    }
                return ((s8)(1));
            }
        return pp_ld_s8(((u32)((((u32)(((u32)((((((u32)(arg0)) + 2148859904u)))))) + (u32)(((-25756))) * 1u)))));
    }
}

PPRet pp_thunk_func_800DDF28(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800DDF28((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800DDF28 = { "func_800DDF28", 0x800DDF28u, "i", 'i', 8, pp_thunk_func_800DDF28, 'g' };
