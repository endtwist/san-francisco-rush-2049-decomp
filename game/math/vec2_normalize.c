/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vec2_normalize
 *   ROM addr : 0x800BDD90   size: 108 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/func_800BDD90.c (byte-matched; lock src/blob/func_800BDD90.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/vec2_normalize.c (see docs/058). */
#include "pp_rt.h"

f32 pp_vec2_normalize(u32 arg0);

/* vec2_normalize @ 0x800BDD90: mechanically ported by port.py */
f32 pp_vec2_normalize(u32 arg0)
{
    {
        f32 temp_f0;
        f32 temp_f12;
        f32 temp_f16;
        f32 temp_f2;
        temp_f2 = pp_ld_f32(arg0 + 1 * 4u);
        temp_f12 = pp_ld_f32(arg0 + 0 * 4u);
        temp_f0 = sqrtf(temp_f2 * temp_f2 + temp_f12 * temp_f12);
        if (temp_f0 != 0.0f)
            {
                temp_f16 = 1.0f / temp_f0;
                pp_st_f32(arg0 + 0 * 4u, temp_f12 * temp_f16);
                pp_st_f32(arg0 + 1 * 4u, temp_f2 * temp_f16);
            }
        else
            {
                pp_st_f32(arg0 + 1 * 4u, 0.0f);
                pp_st_f32(arg0 + 0 * 4u, 1.0f);
            }
        return temp_f0;
    }
}

PPRet pp_thunk_vec2_normalize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_vec2_normalize(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vec2_normalize = { "vec2_normalize", 0x800BDD90u, "i", 'f', 32, pp_thunk_vec2_normalize, 'g' };
