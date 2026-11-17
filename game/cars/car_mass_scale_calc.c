/*
 * car_mass_scale_calc — computes a car's mass scale factor.
 *
 * Takes a vehicle record and returns (base mass for the car type
 * + (mass-part value - constant 0x80124154) * 0x80124150
 * + the MASS cheat byte at 0x80143F1C * 0x80124150) times a factor taken
 * from the tune table entry for the vehicle's tune type (stride 44 from
 * 0x801116D4). carsetup stores the result in the vehicle's mass scale.
 *
 * ROM: 0x800D0B14 (140 bytes)
 */
#include "pp_rt.h"

f32 pp_car_mass_scale_calc(u32 arg0);

f32 pp_car_mass_scale_calc(u32 arg0)
{
    {
        f32 d = 0.0f;
        if (pp_ld_f32(0x80124150u))
            {
            }
        d = pp_ld_f32(0x80111274u + (u32)pp_ld_s8(arg0 + 14 * 1u) * 4u) - pp_ld_f32(0x80124154u);
        return ((pp_ld_f32(0x80110DD8u + pp_ld_u8(arg0 + 8 * 1u) * 4u) + d * pp_ld_f32(0x80124150u)) + (f32)pp_ld_s8(0x80143F1Cu) * pp_ld_f32(0x80124150u)) * pp_ld_f32(0x801116D4u + (u32)pp_ld_s8(arg0 + 11 * 1u) * 44u + 0 /*.f*/);
    }
}

PPRet pp_thunk_car_mass_scale_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_car_mass_scale_calc(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_mass_scale_calc = { "car_mass_scale_calc", 0x800D0B14u, "i", 'f', 32, pp_thunk_car_mass_scale_calc, 'g' };
