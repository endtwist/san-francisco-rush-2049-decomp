/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80098A54
 *   ROM addr : 0x80098A54   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_80098A54.c (byte-matched; lock src/blob/func_80098A54.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80098A54.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_80098A54(u32 arg0);

/* func_80098A54 @ 0x80098A54: mechanically ported by port.py */
f32 pp_func_80098A54(u32 arg0)
{
    {
        f32 temp_f0;
        f32 temp_f12;
        f32 temp_f14;
        f32 temp_f18;
        f32 temp_f2;
        (temp_f2 = (f32)(pp_ld_f32((arg0 + (u32)(2) * 4u))));
        (temp_f12 = (f32)(pp_ld_f32((arg0 + (u32)(0) * 4u))));
        (temp_f14 = (f32)(pp_ld_f32((arg0 + (u32)(1) * 4u))));
        (temp_f0 = (f32)(sqrtf((((temp_f2 * temp_f2)) + ((((temp_f12 * temp_f12)) + ((temp_f14 * temp_f14))))))));
        if ((temp_f0 != 0x0.0p+0f))
            {
                (temp_f18 = (f32)((0x1.0000000000000p+0f / temp_f0)));
                pp_st_f32((arg0 + (u32)(0) * 4u), ((f32)(((temp_f12 * temp_f18)))));
                pp_st_f32((arg0 + (u32)(1) * 4u), ((f32)(((temp_f14 * temp_f18)))));
                pp_st_f32((arg0 + (u32)(2) * 4u), ((f32)(((temp_f2 * temp_f18)))));
            }
        else
            {
                pp_st_f32((arg0 + (u32)(1) * 4u), 0x0.0p+0f);
                pp_st_f32((arg0 + (u32)(2) * 4u), 0x0.0p+0f);
                pp_st_f32((arg0 + (u32)(0) * 4u), 0x1.0000000000000p+0f);
            }
        return temp_f0;
    }
}

PPRet pp_thunk_func_80098A54(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_80098A54((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80098A54 = { "func_80098A54", 0x80098A54u, "i", 'f', 32, pp_thunk_func_80098A54, 'g' };
