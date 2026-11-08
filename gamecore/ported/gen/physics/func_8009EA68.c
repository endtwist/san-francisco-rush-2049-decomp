/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009EA68
 *   ROM addr : 0x8009EA68   size: 168 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_8009EA68.c (byte-matched; lock src/blob/func_8009EA68.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009EA68.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8009EA68(f32 angle, u32 uv);

/* func_8009EA68 @ 0x8009EA68: mechanically ported by port.py */
void pp_func_8009EA68(f32 angle, u32 uv)
{
    {
        f32 ut;
        f32 sint;
        f32 cost;
        s32 i;
        if ((((angle < (-0x1.a36e2e0000000p-14f))) || ((angle > 0x1.a36e2e0000000p-14f))))
            {
                (sint = (f32)(pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(angle))));
                (cost = (f32)(pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(angle))));
                for ((i = (s32)(0)); (i < 3); (i++))
                    {
                        (ut = (f32)(((pp_ld_f32(((uv + (u32)(0) * 12u) + (u32)(i) * 4u)) * cost) - (pp_ld_f32(((uv + (u32)(1) * 12u) + (u32)(i) * 4u)) * sint))));
                        pp_st_f32(((uv + (u32)(1) * 12u) + (u32)(i) * 4u), ((pp_ld_f32(((uv + (u32)(1) * 12u) + (u32)(i) * 4u)) * cost) + (pp_ld_f32(((uv + (u32)(0) * 12u) + (u32)(i) * 4u)) * sint)));
                        pp_st_f32(((uv + (u32)(0) * 12u) + (u32)(i) * 4u), ut);
                    }
            }
    }
}

PPRet pp_thunk_func_8009EA68(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8009EA68((f32)a[0].v.f, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8009EA68 = { "func_8009EA68", 0x8009EA68u, "fi", 'v', 32, pp_thunk_func_8009EA68, 'g' };
