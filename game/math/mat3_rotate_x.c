/*
 * mat3_rotate_x — rotates a matrix about the x axis, in place.
 *
 * Skipped when |angle| is at most 0.0001. Otherwise, for each column, rows 1 and 2
 * are mixed by cos and sin of the angle (rows 1/2 of the column become
 * row1*cos - row2*sin and row2*cos + row1*sin).
 *
 * ROM: 0x80090F44 (168 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

float nat_rom_sinf(float x);
float nat_rom_cosf(float x);

void mat3_rotate_x(f32 angle, f32 (*uv)[3]);

/* mat3_rotate_x @ 0x80090F44 */
void mat3_rotate_x(f32 angle, f32 (*uv)[3])
{
    f32 ut;
    f32 sint;
    f32 cost;
    s32 i;
    if (angle < -0.0001f || angle > 0.0001f) {
        sint = nat_rom_sinf(angle);
        cost = nat_rom_cosf(angle);
        for (i = 0; i < 3; i++) {
            ut = uv[1][i] * cost - uv[2][i] * sint;
            uv[2][i] = uv[2][i] * cost + uv[1][i] * sint;
            uv[1][i] = ut;
        }
    }
}
