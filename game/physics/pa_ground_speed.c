/*
 * phys_ground_speed — length of a float[3] vector.
 *
 * Computes sqrt(z*z + (x*x + y*y)) in the ROM's operand order. Used by phase G
 * (speed from the local velocity), phase C, the car-car collision code and the AI.
 * Same function as race_vec_mag in game/race/race.c, which is the address's
 * registered adapter.
 *
 * ROM: 0x8008B3C8 (44 bytes)
 */
#include <math.h>
#include "physics/physai.h"

f32 phys_ground_speed(const f32 *v)
{
    f32 x = v[0], y = v[1], z = v[2];
    f32 xy = x * x + y * y;
    return sqrtf(z * z + xy);
}
