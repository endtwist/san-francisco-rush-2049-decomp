/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BDD90
 *   ROM addr : 0x800BDD90   size: 108 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/func_800BDD90.c (byte-matched; lock src/blob/func_800BDD90.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BDD90.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800BDD90(u32 arg0);

/* func_800BDD90 @ 0x800BDD90: mechanically ported by port.py */
f32 pp_func_800BDD90(u32 arg0)
{
    {
        f32 temp_f0;
        f32 temp_f12;
        f32 temp_f16;
        f32 temp_f2;
        (temp_f2 = (f32)(pp_ld_f32((arg0 + (u32)(1) * 4u))));
        (temp_f12 = (f32)(pp_ld_f32((arg0 + (u32)(0) * 4u))));
        (temp_f0 = (f32)(sqrtf((((temp_f2 * temp_f2)) + ((temp_f12 * temp_f12))))));
        if ((temp_f0 != 0x0.0p+0f))
            {
                (temp_f16 = (f32)((0x1.0000000000000p+0f / temp_f0)));
                pp_st_f32((arg0 + (u32)(0) * 4u), ((f32)(((temp_f12 * temp_f16)))));
                pp_st_f32((arg0 + (u32)(1) * 4u), ((f32)(((temp_f2 * temp_f16)))));
            }
        else
            {
                pp_st_f32((arg0 + (u32)(1) * 4u), 0x0.0p+0f);
                pp_st_f32((arg0 + (u32)(0) * 4u), 0x1.0000000000000p+0f);
            }
        return temp_f0;
    }
}

PPRet pp_thunk_func_800BDD90(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800BDD90((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BDD90 = { "func_800BDD90", 0x800BDD90u, "i", 'f', 32, pp_thunk_func_800BDD90, 'g' };
