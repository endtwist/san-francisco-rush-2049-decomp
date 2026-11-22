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
