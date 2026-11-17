/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80090E9C
 *   ROM addr : 0x80090E9C   size: 168 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_80090E9C.c (byte-matched; lock src/blob/func_80090E9C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/func_80090E9C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80090E9C(f32 angle, u32 uv);

/* func_80090E9C @ 0x80090E9C: mechanically ported by port.py */
void pp_func_80090E9C(f32 angle, u32 uv)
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
                        ut = pp_ld_f32(uv + 0 * 12u + (u32)i * 4u) * cost + pp_ld_f32(uv + 2 * 12u + (u32)i * 4u) * sint;
                        pp_st_f32(uv + 2 * 12u + (u32)i * 4u, pp_ld_f32(uv + 2 * 12u + (u32)i * 4u) * cost - pp_ld_f32(uv + 0 * 12u + (u32)i * 4u) * sint);
                        pp_st_f32(uv + 0 * 12u + (u32)i * 4u, ut);
                    }
            }
    }
}

PPRet pp_thunk_func_80090E9C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80090E9C(a[0].v.f, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_80090E9C = { "func_80090E9C", 0x80090E9Cu, "fi", 'v', 32, pp_thunk_func_80090E9C, 'g' };
