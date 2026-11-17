/*
 * trk_lerp3 — blends two 3-float vectors.
 *
 * out[i] = a[i] * (1 - t) + b[i] * t for the three components.
 *
 * ROM: 0x800ACBC4 (84 bytes)
 */
#include "pp_rt.h"

void pp_trk_lerp3(u32 arg0, u32 arg1, f32 arg2, u32 arg3);

/* trk_lerp3 @ 0x800ACBC4 */
void pp_trk_lerp3(u32 arg0, u32 arg1, f32 arg2, u32 arg3)
{
    {
        s16 i;
        f32 c;
        i = 0;
        do
            {
                i = (s16)(i + 1);
                c = 1.0f - arg2;
                pp_st_f32(arg3, pp_ld_f32(arg0 + 0 * 4u) * c + pp_ld_f32(arg1 + 0 * 4u) * arg2);
                ({ u32 _o = arg3; arg3 += 4u; _o; });
                ({ u32 _o = arg0; arg0 += 4u; _o; });
                ({ u32 _o = arg1; arg1 += 4u; _o; });
            }
        while (i < 3);
    }
}

PPRet pp_thunk_trk_lerp3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_trk_lerp3(a[0].v.i, a[1].v.i, a[2].v.f, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_trk_lerp3 = { "trk_lerp3", 0x800ACBC4u, "iifi", 'v', 32, pp_thunk_trk_lerp3, 'g' };
