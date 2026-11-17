/*
 * vec3_mul_mat3 — multiplies a row vector by a 3x3 matrix.
 *
 * arg0 is the vector, arg2 the row-major matrix, arg1 the result:
 * result[k] = v[0]*m[0][k] + v[1]*m[1][k] + v[2]*m[2][k].
 *
 * ROM: 0x8009E820 (148 bytes)
 */
#include "pp_rt.h"

void pp_vec3_mul_mat3(u32 arg0, u32 arg1, u32 arg2);

/* vec3_mul_mat3 @ 0x8009E820 */
void pp_vec3_mul_mat3(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32(arg1 + 0 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 0 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 3 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 6 * 4u));
        pp_st_f32(arg1 + 1 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 1 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 4 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 7 * 4u));
        pp_st_f32(arg1 + 2 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 2 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 5 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 8 * 4u));
    }
}

PPRet pp_thunk_vec3_mul_mat3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vec3_mul_mat3(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_vec3_mul_mat3 = { "vec3_mul_mat3", 0x8009E820u, "iii", 'v', 32, pp_thunk_vec3_mul_mat3, 'g' };
