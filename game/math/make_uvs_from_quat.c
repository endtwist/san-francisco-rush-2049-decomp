/*
 * make_uvs_from_quat — converts a quaternion to a 3x3 rotation matrix.
 *
 * `q` holds four floats (q1..q4, with q4 as the scalar term in the products) and
 * `uvs` receives nine floats. The quaternion is normalised by the factor 1 / |q|^2
 * (0 when the length is 0) while the entries are formed, so it does not need to be
 * a unit quaternion.
 *
 * ROM: 0x800CFE74 (408 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

void make_uvs_from_quat(const f32 *q, f32 (*uvs)[3]);

/* make_uvs_from_quat @ 0x800CFE74 */
void make_uvs_from_quat(const f32 *q, f32 (*uvs)[3])
{
    f32 Nq;
    f32 q1;
    f32 q2;
    f32 q3;
    f32 q4;
    f32 q11;
    f32 q22;
    f32 q33;
    f32 q44;
    f32 q12;
    f32 q13;
    f32 q14;
    f32 q23;
    f32 q24;
    f32 q34;
    f32 s;
    q1 = q[0];
    q2 = q[1];
    q3 = q[2];
    q4 = q[3];
    q11 = q1 * q1;
    q22 = q2 * q2;
    q33 = q3 * q3;
    q44 = q4 * q4;
    q14 = q1 * q4;
    q13 = q1 * q3;
    q12 = q1 * q2;
    q24 = q2 * q4;
    q23 = q2 * q3;
    q34 = q3 * q4;
    Nq = ((q11 + q22) + q33) + q44;
    s = Nq > 0.0f ? 1.0f / Nq : 0.0f;
    uvs[0][0] = s * (((q11 + q22) - q33) - q44);
    uvs[0][1] = s * ((f32)2 * (q23 - q14));
    uvs[0][2] = s * ((f32)2 * (q24 + q13));
    uvs[1][0] = s * ((f32)2 * (q23 + q14));
    uvs[1][1] = s * (((q11 - q22) + q33) - q44);
    uvs[1][2] = s * ((f32)2 * (q34 - q12));
    uvs[2][0] = s * ((f32)2 * (q24 - q13));
    uvs[2][1] = s * ((f32)2 * (q34 + q12));
    uvs[2][2] = s * (((q11 - q22) - q33) + q44);
}

PPRet pp_thunk_make_uvs_from_quat(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 q[4], m[3][3], m0[3][3];
    nat_words_get(a[0].v.i, q, 4);
    nat_words_get(a[1].v.i, m, 9);
    memcpy(m0, m, sizeof m0);
    make_uvs_from_quat(q, m);
    nat_words_put(a[1].v.i, m, m0, 9);
    return r;
}
const PPPortInfo pp_info_make_uvs_from_quat = { "make_uvs_from_quat", 0x800CFE74u, "ii", 'v', 32, pp_thunk_make_uvs_from_quat, 'g' };
