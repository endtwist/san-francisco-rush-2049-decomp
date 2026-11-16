/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80092D80
 *   ROM addr : 0x80092D80   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092D80.c (byte-matched; lock src/blob/func_80092D80.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80092D80.c (see docs/058). */
#include "pp_rt.h"

s8 pp_func_80092D80(s32 arg0);

/* func_80092D80 @ 0x80092D80: mechanically ported by port.py */
s8 pp_func_80092D80(s32 arg0)
{
    {
        u32 temp_v1;
        (temp_v1 = (u32)(((u32)(((u32)(((arg0 * 20))) * 1u + (u32)((0x80156D38u)))))));
        if ((pp_ld_s32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(12) * 1u)))))) == 0))
            {
                return ((s8)(0));
            }
        if ((((s32)(pp_ld_s8((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(1) * 1u)))))))) == 0))
            {
                return ((s8)(0));
            }
        return pp_ld_s8((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(3) * 1u))))));
    }
}

PPRet pp_thunk_func_80092D80(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80092D80((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80092D80 = { "func_80092D80", 0x80092D80u, "i", 'i', 8, pp_thunk_func_80092D80, 'g' };
