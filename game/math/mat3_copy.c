/*
 * mat3_copy — copies a 3x3 float matrix.
 *
 * A plain copy of nine floats from `src` to `dst`, with no arithmetic.
 *
 * ROM: 0x8008D6B0 (76 bytes)
 */
#include "native/types.h"

void mat3_copy(const f32 *src, f32 *dst);

void mat3_copy(const f32 *src, f32 *dst)
{
    s32 i;
    for (i = 0; i < 9; i++)
        dst[i] = src[i];
}
