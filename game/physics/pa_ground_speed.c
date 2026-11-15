/* gamecore/physics/pa_ground_speed.c — 0x8008B3C8 (44 bytes): |v| of a
 * float[3] (docs/067). Used by phase G (car speed from the local velocity),
 * phase C, 0x800CE358 and the AI. Same function as race_vec_mag
 * (gamecore/race/race.c), which is the address's registered hand adapter;
 * this one takes the mirror address as the ROM does.
 *
 * ROM: f4 = x*x; f6 = y*y; f8 = f4 + f6; f10 = z*z; f0 = f10 + f8; sqrt.s.
 * The sum order is the ROM's (z² + (x² + y²)). */
#include "physics/physai.h"

f32 phys_ground_speed(u32 v)
{
    f32 x = LDF(v + 0), y = LDF(v + 4), z = LDF(v + 8);
    f32 xy = x * x + y * y;
    return sqrtf(z * z + xy);
}
