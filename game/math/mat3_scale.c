/*
 * mat3_scale — copies a 3x3 matrix, multiplying every entry by a scalar.
 *
 * All nine floats of `src` times `scale` go to `dst`.
 *
 * ROM: 0x8008B32C (116 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);

/* mat3_scale @ 0x8008B32C */
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale)
{
    s32 i;
    s32 j;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            dst[NAT_IDX(i, 3)][NAT_IDX(j, 3)] = src[i][j] * scale;
}

PPRet pp_thunk_mat3_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 src[3][3], dst[3][3], dst0[3][3];
    nat_words_get(a[0].v.i, src, 9);
    nat_words_get(a[1].v.i, dst, 9);
    memcpy(dst0, dst, sizeof dst0);
    mat3_scale((const f32 (*)[3])src, dst, a[2].v.f);
    nat_words_put(a[1].v.i, dst, dst0, 9);
    return r;
}
const PPPortInfo pp_info_mat3_scale = { "mat3_scale", 0x8008B32Cu, "iif", 'v', 32, pp_thunk_mat3_scale, 'g' };
