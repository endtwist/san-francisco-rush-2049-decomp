/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_mass_scale_calc
 *   ROM addr : 0x800D0B14   size: 140 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_800D0B14.c (byte-matched; lock src/blob/func_800D0B14.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/cars/car_mass_scale_calc.c (see docs/058). */
#include "pp_rt.h"

f32 pp_car_mass_scale_calc(u32 arg0);

/* car_mass_scale_calc @ 0x800D0B14: mechanically ported by port.py */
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
