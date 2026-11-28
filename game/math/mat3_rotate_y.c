/*
 * mat3_rotate_y — rotates a matrix about the y axis, in place.
 *
 * Skipped when |angle| is at most 0.0001. Otherwise, for each column, rows 0 and 2
 * are mixed by cos and sin of the angle (row 0 becomes row0*cos + row2*sin, row 2
 * becomes row2*cos - row0*sin).
 *
 * ROM: 0x80090E9C (168 bytes)
 */
#include "native/types.h"

float lib_rom_sinf(float x);
float lib_rom_cosf(float x);

void mat3_rotate_y(f32 angle, f32 (*uv)[3]);

void mat3_rotate_y(f32 angle, f32 (*uv)[3])
{
    f32 ut;
    f32 sint;
    f32 cost;
    s32 i;
    if (angle < -0.0001f || angle > 0.0001f) {
        sint = lib_rom_sinf(angle);
        cost = lib_rom_cosf(angle);
        for (i = 0; i < 3; i++) {
            ut = uv[0][i] * cost + uv[2][i] * sint;
            uv[2][i] = uv[2][i] * cost - uv[0][i] * sint;
            uv[0][i] = ut;
        }
    }
}
