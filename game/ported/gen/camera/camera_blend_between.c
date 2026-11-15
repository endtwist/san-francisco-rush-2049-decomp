/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_blend_between
 *   ROM addr : 0x800BEE2C   size: 496 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_blend_between.c (byte-matched; lock src/blob/camera_blend_between.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_blend_between.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_blend_between(u32 car, u32 out);

/* camera_blend_between @ 0x800BEE2C: mechanically ported by port.py */
void pp_camera_blend_between(u32 car, u32 out)
{
    PP_FRAME(_fp, 24);
    {
        u32 p;
        f32 val;
        if ((pp_ld_s32(0x80150F80u) != 0))
            {
                for ((p = (u32)(pp_ld_u32(0x80150F38u))); (p < (pp_ld_u32(0x80150F38u) + (u32)((pp_ld_s32(0x80150F80u) - 1)) * 64u)); ({ u32 _o = p; p += 64u; _o; }))
                    {
                        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((p + 40 /*.unk28*/) + (u32)(0) * 4u)) - pp_ld_f32(((car + 1940 /*.unk794*/) + (u32)(0) * 4u))));
                        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((p + 40 /*.unk28*/) + (u32)(1) * 4u)) - pp_ld_f32(((car + 1940 /*.unk794*/) + (u32)(1) * 4u))));
                        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((p + 40 /*.unk28*/) + (u32)(2) * 4u)) - pp_ld_f32(((car + 1940 /*.unk794*/) + (u32)(2) * 4u))));
                        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_ai((u32)(((car + 1952 /*.unk7A0*/) + (u32)(0) * 12u))));
                        if ((pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) < 0x0.0p+0f))
                            {
                                continue;
                            }
                        if ((pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) > 0x1.c200000000000p+7f))
                            {
                                continue;
                            }
                        if ((fabsf(pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))) > 0x1.c000000000000p+3f))
                            {
                                continue;
                            }
                        if ((pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) < 0x1.f400000000000p+6f))
                            {
                                (val = (f32)(0x1.8000000000000p-1f));
                            }
                        else
                            if ((pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) < 0x1.c200000000000p+7f))
                                {
                                    (val = (f32)((0x1.0000000000000p+0f - (((0x1.c200000000000p+7f - pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)))) * 0x1.47ae140000000p-9f))));
                                }
                            else
                                {
                                    (val = (f32)(((f32)(1))));
                                }
                        if ((val < pp_ld_f32(out)))
                            {
                                pp_st_f32(out, val);
                            }
                    }
            }
    }
}

PPRet pp_thunk_camera_blend_between(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_blend_between((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_camera_blend_between = { "camera_blend_between", 0x800BEE2Cu, "ii", 'v', 32, pp_thunk_camera_blend_between, 'g' };
