/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_path_point_from_section
 *   ROM addr : 0x800C4078   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C4078.c (byte-matched; lock src/blob/func_800C4078.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/car_path_point_from_section.c (see docs/058). */
#include "pp_rt.h"

void pp_car_path_point_from_section(s16 arg0);

/* car_path_point_from_section @ 0x800C4078: mechanically ported by port.py */
void pp_car_path_point_from_section(s16 arg0)
{
    {
        u32 car;
        car = 0x80152818u + (u32)arg0 * 952u;
        pp_st_s16(car + 826 * 1u, pp_ld_s16(0x80151D18u + (u32)(pp_ld_s16(car + 828 * 1u) * 2 + pp_ld_s16(0x8014AA32u + (u32)(arg0 * 2056) * 1u) * 80) * 1u));
    }
}

PPRet pp_thunk_car_path_point_from_section(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_path_point_from_section((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_path_point_from_section = { "car_path_point_from_section", 0x800C4078u, "i", 'v', 32, pp_thunk_car_path_point_from_section, 'g' };
