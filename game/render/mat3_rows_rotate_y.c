/*
 * mat3_rows_rotate_y — rotates three float triples in their x/z components.
 *
 * For `angle` beyond +-0.001 rad, each of the three 12-byte vectors at `uv`
 * gets (x, z) replaced by (x*cos + z*sin, z*cos - x*sin); y is untouched.
 * Smaller angles leave the vectors alone.
 *
 * ROM: 0x8009EB10 (168 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"

void mat3_rows_rotate_y(f32 angle, f32 (*rows)[3]);

/* Rotates the three row vectors of a 3x3 matrix about the y axis (x and z components). Angles within 0.001 of zero change nothing. */
void mat3_rows_rotate_y(f32 angle, f32 (*rows)[3])
{
    f32 sine;
    f32 cosine;
    s32 i;

    if (angle < -0.001f || angle > 0.001f) {
        sine = nat_rom_sinf(angle);
        cosine = nat_rom_cosf(angle);
        for (i = 0; i < 3; i++) {
            f32 x = rows[i][0] * cosine + rows[i][2] * sine;

            rows[i][2] = rows[i][2] * cosine - rows[i][0] * sine;
            rows[i][0] = x;
        }
    }
}
