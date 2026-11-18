/*
 * trk_lerp3 — blends two 3-float vectors.
 *
 * out[i] = a[i] * (1 - t) + b[i] * t for the three components.
 *
 * ROM: 0x800ACBC4 (84 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_b6.h"

void trk_lerp3(const f32 a[3], const f32 b[3], f32 t, f32 out[3]);

void trk_lerp3(const f32 a[3], const f32 b[3], f32 t, f32 out[3])
{
    f32 c = 1.0f - t;

    out[0] = a[0] * c + b[0] * t;
    out[1] = a[1] * c + b[1] * t;
    out[2] = a[2] * c + b[2] * t;
}

PPRet pp_thunk_trk_lerp3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        f32 va[3], vb[3], vo[3];
        s32 i;
        for (i = 0; i < 3; i++) {
            va[i] = nt_get_f32(a[0].v.i + 4u * (u32)i);
            vb[i] = nt_get_f32(a[1].v.i + 4u * (u32)i);
            vo[i] = nt_get_f32(a[3].v.i + 4u * (u32)i);
        }
        trk_lerp3(va, vb, a[2].v.f, vo);
        for (i = 0; i < 3; i++)
            nt_put_f32(a[3].v.i + 4u * (u32)i, vo[i]);
    }
    return r;
}
const PPPortInfo pp_info_trk_lerp3 = { "trk_lerp3", 0x800ACBC4u, "iifi", 'v', 32, pp_thunk_trk_lerp3, 'g' };
