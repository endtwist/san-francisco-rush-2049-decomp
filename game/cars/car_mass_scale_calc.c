/*
 * car_mass_scale_calc — computes a car's mass scale factor.
 *
 * Takes a car and returns (base mass for the car type
 * + (mass-part value - part_reference) * scale_per_unit
 * + the MASS cheat byte * scale_per_unit) times the mass factor of the
 * tune table entry for the car's tune type. carsetup stores the result in
 * the car's mass scale.
 *
 * ROM: 0x800D0B14 (140 bytes)
 */
#include "pp_rt.h"
#include <assert.h>
#include "native/types.h"
#include "native/nat.h"

f32 car_mass_scale_calc(const Car *car);

f32 car_mass_scale_calc(const Car *car)
{
    assert(car->car_type < 13 && car->mass_type >= 0 && car->mass_type < 6 && car->tune_type_B >= 0 && car->tune_type_B < 2);
    f32 d = mass_part_value[car->mass_type].value - k_car_mass.part_reference;
    return ((car_type_base_mass[car->car_type].mass + d * k_car_mass.scale_per_unit) + (f32)cheats_80143F1C.mass * k_car_mass.scale_per_unit) *
           tune_table[car->tune_type_B].mass_factor;
}

PPRet pp_thunk_car_mass_scale_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.f = car_mass_scale_calc((const Car *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_mass_scale_calc = { "car_mass_scale_calc", 0x800D0B14u, "i", 'f', 32, pp_thunk_car_mass_scale_calc, 'g' };
