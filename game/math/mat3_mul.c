/*
 * mat3_mul — multiplies a 3x3 matrix by another one.
 *
 * out = in x m for row-major float matrices: each row of `in` is combined with the
 * columns of `m`. `out` must not overlap `m` or `in`.
 *
 * ROM: 0x800BF780 (184 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

void mat3_mul(const f32 (*m)[3], const f32 (*in)[3], f32 (*out)[3]);

/* mat3_mul @ 0x800BF780 */
void mat3_mul(const f32 (*m)[3], const f32 (*in)[3], f32 (*out)[3])
{
    s32 i;
    for (i = 0; i < 3; i++) {
        const f32 *row = in[NAT_IDX(i, 3)];
        f32 *dst = out[i];
        dst[0] = (row[0] * m[0][0] + row[1] * m[1][0]) + row[2] * m[2][0];
        dst[1] = (row[0] * m[0][1] + row[1] * m[1][1]) + row[2] * m[2][1];
        dst[2] = (row[0] * m[0][2] + row[1] * m[1][2]) + row[2] * m[2][2];
    }
}

PPRet pp_thunk_mat3_mul(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 m[3][3], in[3][3], out[3][3], out0[3][3];
    nat_words_get(a[0].v.i, m, 9);
    nat_words_get(a[1].v.i, in, 9);
    nat_words_get(a[2].v.i, out, 9);
    memcpy(out0, out, sizeof out0);
    mat3_mul((const f32 (*)[3])m, (const f32 (*)[3])in, out);
    nat_words_put(a[2].v.i, out, out0, 9);
    return r;
}
const PPPortInfo pp_info_mat3_mul = { "mat3_mul", 0x800BF780u, "iii", 'v', 32, pp_thunk_mat3_mul, 'g' };
