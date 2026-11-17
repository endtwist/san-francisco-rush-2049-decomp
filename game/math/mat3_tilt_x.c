/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : mat3_tilt_x
 *   ROM addr : 0x800B5898   size: 168 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B5898.c (byte-matched; lock src/blob/func_800B5898.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/mat3_tilt_x.c (see docs/058). */
#include "pp_rt.h"

void pp_mat3_tilt_x(f32 angle, u32 uv);

/* mat3_tilt_x @ 0x800B5898: mechanically ported by port.py */
void pp_mat3_tilt_x(f32 angle, u32 uv)
{
    {
        f32 ut;
        f32 sint;
        f32 cost;
        s32 i;
        if (angle < -0.001f || angle > 0.001f)
            {
                sint = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(angle));
                cost = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(angle));
                for (i = 0; i < 3; i++)
                    {
                        ut = pp_ld_f32(uv + (u32)i * 12u + 1 * 4u) * cost - pp_ld_f32(uv + (u32)i * 12u + 2 * 4u) * sint;
                        pp_st_f32(uv + (u32)i * 12u + 2 * 4u, pp_ld_f32(uv + (u32)i * 12u + 2 * 4u) * cost + pp_ld_f32(uv + (u32)i * 12u + 1 * 4u) * sint);
                        pp_st_f32(uv + (u32)i * 12u + 1 * 4u, ut);
                    }
            }
    }
}

PPRet pp_thunk_mat3_tilt_x(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_tilt_x(a[0].v.f, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_mat3_tilt_x = { "mat3_tilt_x", 0x800B5898u, "fi", 'v', 32, pp_thunk_mat3_tilt_x, 'g' };
