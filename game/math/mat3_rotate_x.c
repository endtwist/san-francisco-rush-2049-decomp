/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : mat3_rotate_x
 *   ROM addr : 0x80090F44   size: 168 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_80090F44.c (byte-matched; lock src/blob/func_80090F44.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/mat3_rotate_x.c (see docs/058). */
#include "pp_rt.h"

void pp_mat3_rotate_x(f32 angle, u32 uv);

/* mat3_rotate_x @ 0x80090F44: mechanically ported by port.py */
void pp_mat3_rotate_x(f32 angle, u32 uv)
{
    {
        f32 ut;
        f32 sint;
        f32 cost;
        s32 i;
        if (angle < -0.0001f || angle > 0.0001f)
            {
                sint = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(angle));
                cost = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(angle));
                for (i = 0; i < 3; i++)
                    {
                        ut = pp_ld_f32(uv + 1 * 12u + (u32)i * 4u) * cost - pp_ld_f32(uv + 2 * 12u + (u32)i * 4u) * sint;
                        pp_st_f32(uv + 2 * 12u + (u32)i * 4u, pp_ld_f32(uv + 2 * 12u + (u32)i * 4u) * cost + pp_ld_f32(uv + 1 * 12u + (u32)i * 4u) * sint);
                        pp_st_f32(uv + 1 * 12u + (u32)i * 4u, ut);
                    }
            }
    }
}

PPRet pp_thunk_mat3_rotate_x(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_rotate_x(a[0].v.f, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_mat3_rotate_x = { "mat3_rotate_x", 0x80090F44u, "fi", 'v', 32, pp_thunk_mat3_rotate_x, 'g' };
