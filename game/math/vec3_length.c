/*
 * vec3_length — length of a 3D float vector.
 *
 * Returns sqrt(x^2 + y^2 + z^2).
 *
 * ROM: 0x8008B3C8 (44 bytes)
 */
#include "pp_rt.h"

f32 pp_vec3_length(u32 v);

/* vec3_length @ 0x8008B3C8 */
f32 pp_vec3_length(u32 v)
{
    {
        return sqrtf((pp_ld_f32(v + 0 * 4u) * pp_ld_f32(v + 0 * 4u) + pp_ld_f32(v + 1 * 4u) * pp_ld_f32(v + 1 * 4u)) + pp_ld_f32(v + 2 * 4u) * pp_ld_f32(v + 2 * 4u));
    }
}

PPRet pp_thunk_vec3_length(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_vec3_length(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vec3_length = { "vec3_length", 0x8008B3C8u, "i", 'f', 32, pp_thunk_vec3_length, 'g' };
