/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_lights_render
 *   ROM addr : 0x800A6094   size: 284 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/car_lights_render.c (byte-matched; lock src/blob/car_lights_render.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/car_lights_render.c (see docs/058). */
#include "pp_rt.h"

void pp_car_lights_render(s32 view, u32 screen, u32 cam, f32 depth, u32 out);

/* car_lights_render @ 0x800A6094: mechanically ported by port.py */
void pp_car_lights_render(s32 view, u32 screen, u32 cam, f32 depth, u32 out)
{
    PP_FRAME(_fp, 24);
    {
        u32 v = (u32)(0x8017A510u);
        (v += (u32)(view) * 72u);
        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (((((((f32)(((s32)(pp_ld_s16((screen + (u32)(0) * 2u)))))) - pp_ld_f32((v + 44 /*View.center_x*/)))) * depth)) / ((pp_ld_f32((v + 28 /*View.scale_x*/)) * pp_ld_f32((v + 36 /*View.proj_x*/))))));
        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (((((pp_ld_f32((v + 48 /*View.center_y*/)) - ((f32)(((s32)(pp_ld_s16((screen + (u32)(1) * 2u)))))))) * depth)) / ((pp_ld_f32((v + 32 /*View.scale_y*/)) * pp_ld_f32((v + 40 /*View.proj_y*/))))));
        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), depth);
        if (pp_ld_s8(0x80140A04u))
            {
                pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (-pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))));
            }
        if (pp_ld_s8(0x80151AD8u))
            {
                pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (-pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (-pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))));
            }
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(cam)));
        pp_st_f32((out + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + pp_ld_f32(((cam + 36 /*Camera.pos*/) + (u32)(0) * 4u))));
        pp_st_f32((out + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + pp_ld_f32(((cam + 36 /*Camera.pos*/) + (u32)(1) * 4u))));
        pp_st_f32((out + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + pp_ld_f32(((cam + 36 /*Camera.pos*/) + (u32)(2) * 4u))));
    }
}

PPRet pp_thunk_car_lights_render(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_lights_render((s32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (f32)a[3].v.f, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_car_lights_render = { "car_lights_render", 0x800A6094u, "iiifi", 'v', 32, pp_thunk_car_lights_render, 'g' };
