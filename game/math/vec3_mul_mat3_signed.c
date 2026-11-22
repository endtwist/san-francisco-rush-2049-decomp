/*
 * vec3_mul_mat3_signed — row vector times a 3x3 matrix with sign flips.
 *
 * Like vec3_mul_mat3, but the terms carry signs: result x = v0*m00 - v1*m10 - v2*m20,
 * result y = -v0*m01 + v1*m11 + v2*m21 and result z = -v0*m02 + v1*m12 + v2*m22.
 *
 * ROM: 0x8008C544 (156 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"

void vec3_mul_mat3_signed(const f32 *vec, f32 *out, const f32 *mat);

/* vec3_mul_mat3_signed @ 0x8008C544 */
void vec3_mul_mat3_signed(const f32 *vec, f32 *out, const f32 *mat)
{
    /* out may be vec: each line reads vec again after the lines above were written, as the original does */
    out[0] = (vec[0] * mat[0] - vec[1] * mat[3]) - vec[2] * mat[6];
    out[1] = (-vec[0] * mat[1] + vec[1] * mat[4]) + vec[2] * mat[7];
    out[2] = (-vec[0] * mat[2] + vec[1] * mat[5]) + vec[2] * mat[8];
}
