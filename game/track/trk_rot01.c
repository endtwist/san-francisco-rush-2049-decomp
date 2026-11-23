/*
 * trk_rot01 — rotates the first two rows of a 3x3 matrix.
 *
 * Arguments are a sine, a cosine and the matrix. For each column, row 0 becomes
 * row0 * cos - row1 * sin and row 1 becomes row1 * cos + row0 * sin.
 *
 * ROM: 0x800AD090 (152 bytes)
 */
#include "native/types.h"

void trk_rot01(f32 sine, f32 cosine, f32 m[3][3]);

void trk_rot01(f32 sine, f32 cosine, f32 m[3][3])
{
    s32 c;

    for (c = 0; c < 3; c++) {
        f32 result = m[0][c] * cosine - m[1][c] * sine;
        m[1][c] = m[1][c] * cosine + m[0][c] * sine;
        m[0][c] = result;
    }
}
