/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DDEA4
 *   ROM addr : 0x800DDEA4   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DDEA4.c (byte-matched; lock src/blob/func_800DDEA4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DDEA4.c (see docs/058). */
#include "pp_rt.h"

s8 pp_func_800DDEA4(s32 arg0);

/* func_800DDEA4 @ 0x800DDEA4: mechanically ported by port.py */
s8 pp_func_800DDEA4(s32 arg0)
{
    {
        if ((arg0 == (-1)))
            {
                if ((((s32)(pp_ld_s8(0x80149B74u))) == 0))
                    {
                        return ((s8)(0));
                    }
                if ((((s32)(pp_ld_s8(0x80149B75u))) == 0))
                    {
                        return ((s8)(0));
                    }
                if ((((s32)(pp_ld_s8(0x80149B76u))) == 0))
                    {
                        return ((s8)(0));
                    }
                if ((((s32)(pp_ld_s8(0x80149B77u))) == 0))
                    {
                        return ((s8)(0));
                    }
                return ((s8)(1));
            }
        return pp_ld_s8(((u32)((((u32)(((u32)((((((u32)(arg0)) + 2148859904u)))))) + (u32)(((-25740))) * 1u)))));
    }
}

PPRet pp_thunk_func_800DDEA4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800DDEA4((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800DDEA4 = { "func_800DDEA4", 0x800DDEA4u, "i", 'i', 8, pp_thunk_func_800DDEA4, 'g' };
