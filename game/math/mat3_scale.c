/*
 * mat3_scale — copies a 3x3 matrix, multiplying every entry by a scalar.
 *
 * All nine floats of `src` times `scale` go to `dst`.
 *
 * ROM: 0x8008B32C (116 bytes)
 */
#include "native/types.h"

void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);

void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale)
{
    s32 i;
    s32 j;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            dst[i][j] = src[i][j] * scale;
}
