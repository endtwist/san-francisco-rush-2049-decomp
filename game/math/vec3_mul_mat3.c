/*
 * vec3_mul_mat3 — multiplies a row vector by a 3x3 matrix.
 *
 * arg0 is the vector, arg2 the row-major matrix, arg1 the result:
 * result[k] = v[0]*m[0][k] + v[1]*m[1][k] + v[2]*m[2][k].
 *
 * ROM: 0x8009E820 (148 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"

void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);

/* vec3_mul_mat3 @ 0x8009E820 */
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat)
{
    s32 k;
    /* out may be vec: every column reads vec again, after the earlier columns were written, as the original does */
    for (k = 0; k < 3; k++)
        out[k] = (vec[0] * mat[0 * 3 + k] + vec[1] * mat[1 * 3 + k]) + vec[2] * mat[2 * 3 + k];
}
