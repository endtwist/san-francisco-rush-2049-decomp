/*
 * view_projection_set — sets a view's projection.
 *
 * Computes the projection from the view's zoom (arctangent and tangent of the
 * zoom).
 *
 * Native: the view is arr_8017A510[idx] (the model's view descriptor; the descriptor pointer the original returns is the descriptor);
 * invy is the model's u32 word holding the float (nat_bits.h); the arctangent and tangent are ROM routines reached through the registry.
 *
 * ROM: 0x800A5744 (452 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef view_projection_set   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_bits.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

arr_8017A510_t *view_projection_set(s32 idx, f32 fovx, f32 fovy, f32 width, f32 height, f32 nearz, f32 farz);

/* view_projection_set @ 0x800A5744 */
arr_8017A510_t *view_projection_set(s32 idx, f32 fovx, f32 fovy, f32 width, f32 height, f32 nearz, f32 farz)
{
    arr_8017A510_t *v = &arr_8017A510[NAT_IDX(idx, 4)];
    f32 fx;
    f32 fy;
    f32 h;

    v->w = width;
    v->h = height;
    v->nearz = nearz;
    v->farz = farz;
    if (video.height > 240)
        v->aspect = width / (height / 2.0f);
    else
        v->aspect = width / height;
    if (fovx > 0.0f) {
        fx = fovx * 0.017453292f;
        if (fovy > 0.0f) {
            fy = fovy * 0.017453292f;
        } else {
            if (video.height > 240)
                h = height / 2.0f;
            else
                h = height;
            fy = rom_atanf((rom_tanf(fx / 2.0f) * h) / width) * (f32)2;
        }
        v->ortho = 0;
    } else {
        fy = fx = 1.5707964f;
        v->ortho = 1;
    }
    v->fovx = fx;
    v->fovy = fy;
    v->tanx = rom_tanf(fx / 2.0f);
    v->tany = rom_tanf(v->fovy / 2.0f);
    v->invy = nat_f32_bits(0.5f / v->tany);   /* the model types the word u32 */
    v->invx = 0.5f / v->tanx;
    return v;
}

PPRet pp_thunk_view_projection_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = nat_map_n64(view_projection_set((s32)a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f));
    return r;
}
const PPPortInfo pp_info_view_projection_set = { "view_projection_set", 0x800A5744u, "iffffff", 'i', 32, pp_thunk_view_projection_set, 'g' };
