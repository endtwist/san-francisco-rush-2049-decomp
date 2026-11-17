/*
 * vec2_normalize — normalises a 2D float vector in place and returns its length.
 *
 * For a zero-length vector it stores (1, 0) instead and returns 0.
 *
 * ROM: 0x800BDD90 (108 bytes)
 */
#include "pp_rt.h"

f32 pp_vec2_normalize(u32 arg0);

/* vec2_normalize @ 0x800BDD90 */
f32 pp_vec2_normalize(u32 arg0)
{
    {
        f32 temp_f0;
        f32 temp_f12;
        f32 temp_f16;
        f32 temp_f2;
        temp_f2 = pp_ld_f32(arg0 + 1 * 4u);
        temp_f12 = pp_ld_f32(arg0 + 0 * 4u);
        temp_f0 = sqrtf(temp_f2 * temp_f2 + temp_f12 * temp_f12);
        if (temp_f0 != 0.0f)
            {
                temp_f16 = 1.0f / temp_f0;
                pp_st_f32(arg0 + 0 * 4u, temp_f12 * temp_f16);
                pp_st_f32(arg0 + 1 * 4u, temp_f2 * temp_f16);
            }
        else
            {
                pp_st_f32(arg0 + 1 * 4u, 0.0f);
                pp_st_f32(arg0 + 0 * 4u, 1.0f);
            }
        return temp_f0;
    }
}

PPRet pp_thunk_vec2_normalize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_vec2_normalize(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vec2_normalize = { "vec2_normalize", 0x800BDD90u, "i", 'f', 32, pp_thunk_vec2_normalize, 'g' };
