/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : viewport_scale
 *   ROM addr : 0x800A7508   size: 808 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/viewport_scale.c (byte-matched; lock src/blob/viewport_scale.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/viewport_scale.c (see docs/058). */
#include "pp_rt.h"

void pp_viewport_scale(f32 x, f32 y);

/* viewport_scale @ 0x800A7508: mechanically ported by port.py */
void pp_viewport_scale(f32 x, f32 y)
{
    {
        s32 i;
        u32 record;
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8(0x80146204u)))); (i++))
            {
                (record = (u32)((0x8017A510u + (u32)(i) * 72u)));
                pp_st_u16((pp_ld_u32((record + 4 /*Record.bounds*/)) + (u32)(0) * 2u), ((u16)(pp_f2i_u32(((((f32)(((u32)(pp_ld_u16((pp_ld_u32((record + 4 /*Record.bounds*/)) + (u32)(0) * 2u)))))) * x))))));
                pp_st_u16((pp_ld_u32((record + 4 /*Record.bounds*/)) + (u32)(2) * 2u), ((u16)(pp_f2i_u32(((((f32)(((u32)(pp_ld_u16((pp_ld_u32((record + 4 /*Record.bounds*/)) + (u32)(2) * 2u)))))) * x))))));
                ({ u32 _t1 = (record + 36 /*Record.x0*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(x))); });
                ({ u32 _t2 = (record + 44 /*Record.x1*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(x))); });
                pp_st_u16((pp_ld_u32((record + 4 /*Record.bounds*/)) + (u32)(1) * 2u), ((u16)(pp_f2i_u32(((((f32)(((u32)(pp_ld_u16((pp_ld_u32((record + 4 /*Record.bounds*/)) + (u32)(1) * 2u)))))) * y))))));
                pp_st_u16((pp_ld_u32((record + 4 /*Record.bounds*/)) + (u32)(3) * 2u), ((u16)(pp_f2i_u32(((((f32)(((u32)(pp_ld_u16((pp_ld_u32((record + 4 /*Record.bounds*/)) + (u32)(3) * 2u)))))) * y))))));
                ({ u32 _t3 = (record + 40 /*Record.y0*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(y))); });
                ({ u32 _t4 = (record + 48 /*Record.y1*/); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) * (f32)(y))); });
            }
    }
}

PPRet pp_thunk_viewport_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_viewport_scale((f32)a[0].v.f, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_viewport_scale = { "viewport_scale", 0x800A7508u, "ff", 'v', 32, pp_thunk_viewport_scale, 'g' };
