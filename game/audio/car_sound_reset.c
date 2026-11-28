/*
 * car_sound_reset — silences a car's sounds and clears its sound state.
 *
 * Takes a car index. Clears Car.selected, calls car_sounds_stop on the car, and zeroes the four wheel power values
 * (level_vj_level, wheel_b, wheel_c, wheel_d).
 *
 * ROM: 0x800D5828 (100 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

void car_sounds_stop(Car *car);

void car_sound_reset(s16 arg0)
{
    Car *car = &ARRAY_AT(cars, arg0);

    car->selected = 0;
    car_sounds_stop(car);
    car->wheel_b = 0.0f;
    car->wheel_c = 0.0f;
    car->wheel_d = 0.0f;
    car->level_vj_level = 0.0f;
}
