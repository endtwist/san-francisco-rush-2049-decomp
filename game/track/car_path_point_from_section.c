/*
 * car_path_point_from_section — looks up a car's path point from its section.
 *
 * Sets the s16 at +826 of the car record (0x80152818 + 952 * car) from the
 * table at 0x80151D18, indexed by the car's s16 at +828 plus the section
 * (s16 at 0x8014AA32 in its 2056-byte state record) times 40 entries.
 *
 * ROM: 0x800C4078 (112 bytes)
 */
#include "pp_rt.h"

void pp_car_path_point_from_section(s16 arg0);

/* car_path_point_from_section @ 0x800C4078 */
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
