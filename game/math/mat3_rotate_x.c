/*
 * mat3_rotate_x — rotates a matrix about the x axis, in place.
 *
 * Skipped when |angle| is at most 0.0001. Otherwise, for each column, rows 1 and 2
 * are mixed by cos and sin of the angle (rows 1/2 of the column become
 * row1*cos - row2*sin and row2*cos + row1*sin).
 *
 * ROM: 0x80090F44 (168 bytes)
 */
#include "native/types.h"

float lib_rom_sinf(float x);
float lib_rom_cosf(float x);

void mat3_rotate_x(f32 angle, f32 (*uv)[3]);

void mat3_rotate_x(f32 angle, f32 (*uv)[3])
{
    f32 ut;
    f32 sint;
    f32 cost;
    s32 i;
    if (angle < -0.0001f || angle > 0.0001f) {
        sint = lib_rom_sinf(angle);
        cost = lib_rom_cosf(angle);
        for (i = 0; i < 3; i++) {
            ut = uv[1][i] * cost - uv[2][i] * sint;
            uv[2][i] = uv[2][i] * cost + uv[1][i] * sint;
            uv[1][i] = ut;
        }
    }
}
