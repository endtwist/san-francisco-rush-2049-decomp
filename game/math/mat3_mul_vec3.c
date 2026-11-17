/*
 * mat3_mul_vec3 — multiplies a 3x3 matrix by a vector.
 *
 * arg0 is the vector, arg2 the row-major matrix, arg1 the result: result[k] is the
 * dot product of the vector with row k of the matrix.
 *
 * ROM: 0x800A61B0 (148 bytes)
 */
#include "pp_rt.h"

void pp_mat3_mul_vec3(u32 arg0, u32 arg1, u32 arg2);

/* mat3_mul_vec3 @ 0x800A61B0 */
void pp_mat3_mul_vec3(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32(arg1 + 0 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 0 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 1 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 2 * 4u));
        pp_st_f32(arg1 + 1 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 3 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 4 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 5 * 4u));
        pp_st_f32(arg1 + 2 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 6 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 7 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 8 * 4u));
    }
}

PPRet pp_thunk_mat3_mul_vec3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_mul_vec3(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_mat3_mul_vec3 = { "mat3_mul_vec3", 0x800A61B0u, "iii", 'v', 32, pp_thunk_mat3_mul_vec3, 'g' };
