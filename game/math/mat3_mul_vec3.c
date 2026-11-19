/*
 * mat3_mul_vec3 — multiplies a 3x3 matrix by a vector.
 *
 * arg0 is the vector, arg2 the row-major matrix, arg1 the result: result[k] is the
 * dot product of the vector with row k of the matrix.
 *
 * ROM: 0x800A61B0 (148 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);

/* mat3_mul_vec3 @ 0x800A61B0 */
void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat)
{
    s32 k;
    /* out may be vec: every row reads vec again, after the earlier rows were written, as the original does */
    for (k = 0; k < 3; k++)
        out[k] = (vec[0] * mat[k * 3 + 0] + vec[1] * mat[k * 3 + 1]) + vec[2] * mat[k * 3 + 2];
}

PPRet pp_thunk_mat3_mul_vec3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 a_vec = a[0].v.i, a_out = a[1].v.i, a_mat = a[2].v.i;
    f32 vec[3], out[3], mat[9];
    f32 *o = out;
    nat_f32_in(vec, a_vec, 3);
    nat_f32_in(mat, a_mat, 9);
    if (a_out == a_vec) o = vec; else nat_f32_in(out, a_out, 3);
    mat3_mul_vec3(vec, o, mat);
    nat_f32_out(o, a_out, 3);
    return r;
}
const PPPortInfo pp_info_mat3_mul_vec3 = { "mat3_mul_vec3", 0x800A61B0u, "iii", 'v', 32, pp_thunk_mat3_mul_vec3, 'g' };
