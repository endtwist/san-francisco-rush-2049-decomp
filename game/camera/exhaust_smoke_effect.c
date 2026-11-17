/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : exhaust_smoke_effect
 *   ROM addr : 0x800A5744   size: 452 bytes   image: game (0x80086A50)
 *   subsystem: effects
 *   source   : SFRush2049-decomp/src/blob/exhaust_smoke_effect.c (byte-matched; lock src/blob/exhaust_smoke_effect.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/exhaust_smoke_effect.c (see docs/058). */
#include "pp_rt.h"

u32 pp_exhaust_smoke_effect(s32 idx, f32 fovx, f32 fovy, f32 width, f32 height, f32 nearz, f32 farz);

/* exhaust_smoke_effect @ 0x800A5744: mechanically ported by port.py */
u32 pp_exhaust_smoke_effect(s32 idx, f32 fovx, f32 fovy, f32 width, f32 height, f32 nearz, f32 farz)
{
    {
        u32 v = 0x8017A510u + (u32)idx * 72u;
        f32 fx;
        f32 fy;
        f32 h;
        pp_st_f32(v + 36 /*View.width*/, width);
        pp_st_f32(v + 40 /*View.height*/, height);
        pp_st_f32(v + 44 /*View.nearz*/, nearz);
        pp_st_f32(v + 48 /*View.farz*/, farz);
        if (pp_ld_s32(0x8002AFC4u) > 240)
            {
                pp_st_f32(v + 52 /*View.aspect*/, width / (height / 2.0f));
            }
        else
            {
                pp_st_f32(v + 52 /*View.aspect*/, width / height);
            }
        if (fovx > 0.0f)
            {
                fx = fovx * 0.017453292f;
                if (fovy > 0.0f)
                    {
                        fy = fovy * 0.017453292f;
                    }
                else
                    {
                        if (pp_ld_s32(0x8002AFC4u) > 240)
                            {
                                h = height / 2.0f;
                            }
                        else
                            {
                                h = height;
                            }
                        fy = pp_call_f(0x8008C720u, "f", "func_8008C720", 1, pp_af((pp_call_f(0x800A557Cu, "f", "func_800A557C", 1, pp_af(fx / 2.0f)) * h) / width)) * (f32)2;
                    }
                pp_st_s32(v + 8 /*View.ortho*/, 0);
            }
        else
            {
                fy = fx = 1.5707964f;
                pp_st_s32(v + 8 /*View.ortho*/, 1);
            }
        pp_st_f32(v + 12 /*View.fovx*/, fx);
        pp_st_f32(v + 16 /*View.fovy*/, fy);
        pp_st_f32(v + 20 /*View.tanx*/, pp_call_f(0x800A557Cu, "f", "func_800A557C", 1, pp_af(fx / 2.0f)));
        pp_st_f32(v + 24 /*View.tany*/, pp_call_f(0x800A557Cu, "f", "func_800A557C", 1, pp_af(pp_ld_f32(v + 16 /*View.fovy*/) / 2.0f)));
        pp_st_f32(v + 32 /*View.invy*/, 0.5f / pp_ld_f32(v + 24 /*View.tany*/));
        pp_st_f32(v + 28 /*View.invx*/, 0.5f / pp_ld_f32(v + 20 /*View.tanx*/));
        return v;
    }
}

PPRet pp_thunk_exhaust_smoke_effect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_exhaust_smoke_effect((s32)a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f);
    return r;
}
const PPPortInfo pp_info_exhaust_smoke_effect = { "exhaust_smoke_effect", 0x800A5744u, "iffffff", 'i', 32, pp_thunk_exhaust_smoke_effect, 'g' };
