/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vec3_normalize_safe
 *   ROM addr : 0x80098A54   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_80098A54.c (byte-matched; lock src/blob/func_80098A54.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/vec3_normalize_safe.c (see docs/058). */
#include "pp_rt.h"

f32 pp_vec3_normalize_safe(u32 arg0);

/* vec3_normalize_safe @ 0x80098A54: mechanically ported by port.py */
f32 pp_vec3_normalize_safe(u32 arg0)
{
    {
        f32 temp_f0;
        f32 temp_f12;
        f32 temp_f14;
        f32 temp_f18;
        f32 temp_f2;
        temp_f2 = pp_ld_f32(arg0 + 2 * 4u);
        temp_f12 = pp_ld_f32(arg0 + 0 * 4u);
        temp_f14 = pp_ld_f32(arg0 + 1 * 4u);
        temp_f0 = sqrtf(temp_f2 * temp_f2 + (temp_f12 * temp_f12 + temp_f14 * temp_f14));
        if (temp_f0 != 0.0f)
            {
                temp_f18 = 1.0f / temp_f0;
                pp_st_f32(arg0 + 0 * 4u, temp_f12 * temp_f18);
                pp_st_f32(arg0 + 1 * 4u, temp_f14 * temp_f18);
                pp_st_f32(arg0 + 2 * 4u, temp_f2 * temp_f18);
            }
        else
            {
                pp_st_f32(arg0 + 1 * 4u, 0.0f);
                pp_st_f32(arg0 + 2 * 4u, 0.0f);
                pp_st_f32(arg0 + 0 * 4u, 1.0f);
            }
        return temp_f0;
    }
}

PPRet pp_thunk_vec3_normalize_safe(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_vec3_normalize_safe(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vec3_normalize_safe = { "vec3_normalize_safe", 0x80098A54u, "i", 'f', 32, pp_thunk_vec3_normalize_safe, 'g' };
