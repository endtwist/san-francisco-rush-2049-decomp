/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : gfx_setup_fc
 *   ROM addr : 0x8009EB10   size: 168 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/gfx_setup_fc.c (byte-matched; lock src/blob/gfx_setup_fc.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/gfx_setup_fc.c (see docs/058). */
#include "pp_rt.h"

void pp_gfx_setup_fc(f32 angle, u32 uv);

/* gfx_setup_fc @ 0x8009EB10: mechanically ported by port.py */
void pp_gfx_setup_fc(f32 angle, u32 uv)
{
    {
        f32 ut;
        f32 sint;
        f32 cost;
        s32 i;
        if ((((angle < (-0x1.0624de0000000p-10f))) || ((angle > 0x1.0624de0000000p-10f))))
            {
                (sint = (f32)(pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(angle))));
                (cost = (f32)(pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(angle))));
                for ((i = (s32)(0)); (i < 3); (i++))
                    {
                        (ut = (f32)(((pp_ld_f32(((uv + (u32)(i) * 12u) + (u32)(0) * 4u)) * cost) + (pp_ld_f32(((uv + (u32)(i) * 12u) + (u32)(2) * 4u)) * sint))));
                        pp_st_f32(((uv + (u32)(i) * 12u) + (u32)(2) * 4u), ((pp_ld_f32(((uv + (u32)(i) * 12u) + (u32)(2) * 4u)) * cost) - (pp_ld_f32(((uv + (u32)(i) * 12u) + (u32)(0) * 4u)) * sint)));
                        pp_st_f32(((uv + (u32)(i) * 12u) + (u32)(0) * 4u), ut);
                    }
            }
    }
}

PPRet pp_thunk_gfx_setup_fc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gfx_setup_fc((f32)a[0].v.f, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_gfx_setup_fc = { "gfx_setup_fc", 0x8009EB10u, "fi", 'v', 32, pp_thunk_gfx_setup_fc, 'g' };
