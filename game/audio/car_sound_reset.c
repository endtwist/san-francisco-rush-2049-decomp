/*
 * car_sound_reset — silences a car's sounds and clears its sound state.
 *
 * Takes a car index into the 2056-byte car records at 0x8014A250. Clears the
 * halfword at +1820, calls car_sounds_stop on the car, and zeroes the four
 * floats at +2040, +2044, +2048 and +2052.
 *
 * ROM: 0x800D5828 (100 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_car_sounds_stop(Car *car);
void pp_car_sound_reset(s16 arg0);

void pp_car_sound_reset(s16 arg0)
{
    Car *car = &cars[arg0];

    car->selected = 0;
    pp_car_sounds_stop(car);
    car->wheel_b = 0.0f;
    car->wheel_c = 0.0f;
    car->wheel_d = 0.0f;
    car->level_vj_level = 0.0f;
}

PPRet pp_thunk_car_sound_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sound_reset((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_sound_reset = { "car_sound_reset", 0x800D5828u, "i", 'v', 32, pp_thunk_car_sound_reset, 'g' };
