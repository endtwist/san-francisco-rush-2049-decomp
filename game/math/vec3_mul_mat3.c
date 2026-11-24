/*
 * vec3_mul_mat3 — multiplies a row vector by a 3x3 matrix.
 *
 * `vec` is the vector, `mat` the row-major matrix, `out` the result:
 * out[k] = v[0]*m[0][k] + v[1]*m[1][k] + v[2]*m[2][k]. `out` may be `vec`: every
 * column reads `vec` again, after the earlier columns were written.
 *
 * ROM: 0x8009E820 (148 bytes)
 */
#include "native/types.h"

void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);

void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat)
{
    s32 k;
    /* out may be vec: every column reads vec again, after the earlier columns were written, as the original does */
    for (k = 0; k < 3; k++)
        out[k] = (vec[0] * mat[0 * 3 + k] + vec[1] * mat[1 * 3 + k]) + vec[2] * mat[2 * 3 + k];
}
