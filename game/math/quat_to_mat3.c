/*
 * quat_to_mat3 — converts a quaternion to a 3x3 rotation matrix.
 *
 * `q` holds four floats with q[3] as the scalar term; `mat` receives nine floats.
 * With `normal` nonzero the quaternion is taken to be a unit quaternion
 * (scale 2); otherwise the scale is 2 / |q|^2 (0 for a zero quaternion). The
 * signs of the off-diagonal terms differ between the lower and upper triangles,
 * so the matrix is the transpose of the common right-handed form.
 *
 * ROM: 0x800BFBE8 (384 bytes)
 * Native: float pointer to contiguous storage; the thunk copies the words into a buffer (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

void pp_quat_to_mat3(f32 *mat, const f32 *q, s32 normal);

/* Writes the 3x3 matrix mat[0..8] of the quaternion q[0..3] (q[3] the scalar term); `normal` != 0 says q has unit length. */
void pp_quat_to_mat3(f32 *mat, const f32 *q, s32 normal)
{
    f32 s;
    f32 xs;
    f32 ys;
    f32 zs;
    if (!normal) {
        f32 Nq;
        Nq = ((q[0] * q[0] + q[1] * q[1]) + q[2] * q[2]) + q[3] * q[3];
        s = Nq > 0.0f ? 2.0f / Nq : 0.0f;
    } else
        s = 2.0f;
    xs = q[0] * s;
    ys = q[1] * s;
    zs = q[2] * s;
    {
        f32 xx = q[0] * xs;
        f32 yy = q[1] * ys;
        f32 zz = q[2] * zs;
        mat[0] = 1.0f - (yy + zz);
        mat[4] = 1.0f - (xx + zz);
        mat[8] = 1.0f - (xx + yy);
    }
    {
        f32 xy = q[0] * ys;
        f32 wz = q[3] * zs;
        mat[1] = -(xy + wz);
        mat[3] = -(xy - wz);
    }
    {
        f32 yz = q[1] * zs;
        f32 wx = q[3] * xs;
        mat[5] = -(yz + wx);
        mat[7] = -(yz - wx);
    }
    {
        f32 xz = q[0] * zs;
        f32 wy = q[3] * ys;
        mat[2] = xz - wy;
        mat[6] = xz + wy;
    }
}

PPRet pp_thunk_quat_to_mat3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 *orig, *mat = nb_load_f32(a[0].v.i, 9, &orig), *q = nb_load_f32(a[1].v.i, 4, NULL);
    pp_quat_to_mat3(mat, q, (s32)a[2].v.i);
    nb_store_words(a[0].v.i, mat, orig, 9);
    nb_free(mat); free(orig); nb_free(q);
    return r;
}
const PPPortInfo pp_info_quat_to_mat3 = { "quat_to_mat3", 0x800BFBE8u, "iii", 'v', 32, pp_thunk_quat_to_mat3, 'g' };
