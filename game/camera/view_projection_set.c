/*
 * view_projection_set — sets a view's projection.
 *
 * Computes the projection from the view's zoom (arctangent and tangent of the
 * zoom).
 *
 * ROM: 0x800A5744 (452 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

u32 pp_view_projection_set(s32 idx, f32 fovx, f32 fovy, f32 width, f32 height, f32 nearz, f32 farz);

/* exhaust_smoke_effect @ 0x800A5744 */
u32 pp_view_projection_set(s32 idx, f32 fovx, f32 fovy, f32 width, f32 height, f32 nearz, f32 farz)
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
        if (LD(g_video.height) > 240)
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
                        if (LD(g_video.height) > 240)
                            {
                                h = height / 2.0f;
                            }
                        else
                            {
                                h = height;
                            }
                        fy = rom_atanf((rom_tanf(fx / 2.0f) * h) / width) * (f32)2;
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
        pp_st_f32(v + 20 /*View.tanx*/, rom_tanf(fx / 2.0f));
        pp_st_f32(v + 24 /*View.tany*/, rom_tanf(pp_ld_f32(v + 16 /*View.fovy*/) / 2.0f));
        pp_st_f32(v + 32 /*View.invy*/, 0.5f / pp_ld_f32(v + 24 /*View.tany*/));
        pp_st_f32(v + 28 /*View.invx*/, 0.5f / pp_ld_f32(v + 20 /*View.tanx*/));
        return v;
    }
}

PPRet pp_thunk_view_projection_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_view_projection_set((s32)a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f);
    return r;
}
const PPPortInfo pp_info_view_projection_set = { "view_projection_set", 0x800A5744u, "iffffff", 'i', 32, pp_thunk_view_projection_set, 'g' };
