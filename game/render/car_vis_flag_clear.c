/*
 * car_vis_flag_clear — clears one visibility flag of a car.
 *
 * Works on the flag word of the car (carflags[car]): with arg1 nonzero it clears bit 0x8000, otherwise bit 0x4000.
 *
 * ROM: 0x80092484 (112 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

void car_vis_flag_clear(s16 car, s16 which)
{
    u32 *flags = &ARRAY_AT(carflags, car).flags;

    if (which != 0)
        *flags &= 0xFFFF7FFFu;
    else
        *flags &= ~0x4000u;
}
