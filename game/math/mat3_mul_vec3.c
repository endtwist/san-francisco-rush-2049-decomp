/*
 * mat3_mul_vec3 — multiplies a 3x3 matrix by a vector.
 *
 * `vec` is the vector, `mat` the row-major matrix, `out` the result: out[k] is the
 * dot product of the vector with row k of the matrix. `out` may be `vec`: every row
 * reads `vec` again, after the earlier rows were written.
 *
 * ROM: 0x800A61B0 (148 bytes)
 */
#include "native/types.h"

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat)
{
    s32 k;
    /* out may be vec: every row reads vec again, after the earlier rows were written, as the original does */
    for (k = 0; k < 3; k++)
        out[k] = (vec[0] * mat[k * 3 + 0] + vec[1] * mat[k * 3 + 1]) + vec[2] * mat[k * 3 + 2];
}
