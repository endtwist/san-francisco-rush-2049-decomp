/*
 * vec3_inv_len — reciprocal length of a 3D float vector.
 *
 * Returns 1 / sqrt(x^2 + y^2 + z^2) with the sum floored at the constant at
 * 0x80123888, so a zero vector does not divide by zero.
 *
 * ROM: 0x8008B424 (80 bytes)
 */
#include "pp_rt.h"
#include "state.h"

f32 pp_vec3_inv_len(u32 v);

/* vec3_inv_len @ 0x8008B424 */
f32 pp_vec3_inv_len(u32 v)
{
    {
        f32 sum = (pp_ld_f32(v + 0 * 4u) * pp_ld_f32(v + 0 * 4u) + pp_ld_f32(v + 1 * 4u) * pp_ld_f32(v + 1 * 4u)) + pp_ld_f32(v + 2 * 4u) * pp_ld_f32(v + 2 * 4u);
        if (sum < LD(g_vec3_inv_len.min_length_sq))
            sum = LD(g_vec3_inv_len.min_length_sq);
        return 1.0f / sqrtf(sum);
    }
}

PPRet pp_thunk_vec3_inv_len(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_vec3_inv_len(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vec3_inv_len = { "vec3_inv_len", 0x8008B424u, "i", 'f', 32, pp_thunk_vec3_inv_len, 'g' };
