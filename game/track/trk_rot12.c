/*
 * trk_rot12 — rotates the last two rows of a 3x3 matrix.
 *
 * Arguments are a sine, a cosine and the matrix. For each column, row 1 becomes
 * row1 * cos - row2 * sin and row 2 becomes row2 * cos + row1 * sin.
 *
 * ROM: 0x800ACFF8 (152 bytes)
 */
#include "native/types.h"

void trk_rot12(f32 sine, f32 cosine, f32 m[3][3]);

void trk_rot12(f32 sine, f32 cosine, f32 m[3][3])
{
    s32 c;

    for (c = 0; c < 3; c++) {
        f32 result = m[1][c] * cosine - m[2][c] * sine;
        m[2][c] = m[2][c] * cosine + m[1][c] * sine;
        m[1][c] = result;
    }
}
