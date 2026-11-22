/*
 * make_quat_from_uvs — converts a 3x3 rotation matrix to a quaternion.
 *
 * Reads the matrix at arg0 (row-major, nine floats) and writes four floats at arg1.
 * It picks the largest of the diagonal-based terms (trace test on m[0], m[4], m[8]) to
 * avoid dividing by a small value, writes the quaternion components unnormalised and
 * leaves the scaling to the caller.
 *
 * ROM: 0x800D14F4 (424 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

void make_quat_from_uvs(const f32 (*m)[3], f32 *q);

/* make_quat_from_uvs @ 0x800D14F4 */
void make_quat_from_uvs(const f32 (*m)[3], f32 *q)
{
    f32 m00;
    f32 m22;
    f32 m11;
    f32 sum;
    m00 = m[0][0];
    if (m00 >= 0.0f) {
        m22 = m[2][2];
        m11 = m[1][1];
        if (m22 + m11 >= 0.0f) {
            sum = (1.0f + m00) + m11;
            q[0] = m22 + sum;
            q[1] = m[2][1] - m[1][2];
            q[2] = m[0][2] - m[2][0];
            q[3] = m[1][0] - m[0][1];
            return;
        }
        q[0] = m[2][1] - m[1][2];
        q[1] = ((1.0f + m[0][0]) - m[1][1]) - m[2][2];
        q[2] = m[1][0] + m[0][1];
        q[3] = m[0][2] + m[2][0];
        return;
    }
    if (m[2][2] <= m[1][1]) {
        q[0] = m[0][2] - m[2][0];
        q[1] = m[1][0] + m[0][1];
        q[2] = ((1.0f - m[0][0]) + m[1][1]) - m[2][2];
        q[3] = m[2][1] + m[1][2];
        return;
    }
    q[0] = m[1][0] - m[0][1];
    q[1] = m[0][2] + m[2][0];
    q[2] = m[2][1] + m[1][2];
    q[3] = ((1.0f - m[0][0]) - m[1][1]) + m[2][2];
}

PPRet pp_thunk_make_quat_from_uvs(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 m[3][3], q[4], q0[4];
    nat_words_get(a[0].v.i, m, 9);
    nat_words_get(a[1].v.i, q, 4);
    memcpy(q0, q, sizeof q0);
    make_quat_from_uvs((const f32 (*)[3])m, q);
    nat_words_put(a[1].v.i, q, q0, 4);
    return r;
}
const PPPortInfo pp_info_make_quat_from_uvs = { "make_quat_from_uvs", 0x800D14F4u, "ii", 'v', 32, pp_thunk_make_quat_from_uvs, 'g' };
