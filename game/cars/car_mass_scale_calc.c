/*
 * car_mass_scale_calc -- computes a car's mass scale factor.
 *
 * Takes a car and returns (base mass for the car type + (mass-part value - part_reference) * scale_per_unit + the MASS cheat byte * scale_per_unit)
 * times the mass factor of the tune table entry for the car's tune type. carsetup stores the result in the car's mass scale.
 *
 * ROM: 0x800D0B14
 */
#include "native/types.h"
#include "native/array_bounds.h"

f32 car_mass_scale_calc(const Car *car);

f32 car_mass_scale_calc(const Car *car)
{
    f32 d = ARRAY_AT(mass_part_value, car->mass_type).value - k_car_mass.part_reference;
    return ((ARRAY_AT(car_type_base_mass, car->car_type).mass + d * k_car_mass.scale_per_unit) + (f32)cheat_mass.mass * k_car_mass.scale_per_unit) *
           ARRAY_AT(tune_table, car->tune_type).mass_factor;
}
