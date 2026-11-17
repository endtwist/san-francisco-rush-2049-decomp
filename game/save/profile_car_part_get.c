/*
 * profile_car_part_get — returns one saved part option of a car.
 *
 * Arguments are a profile handle, a car index and an option number. Each car
 * owns a 16-byte entry in the profile data starting at +1860 (a 4-byte checksum
 * sits in front of it at +1856); the function returns the signed byte at
 * +1860 + car * 16 + option.
 *
 * ROM: 0x800CDA60 (48 bytes)
 */
#include "pp_rt.h"

s8 pp_profile_car_part_get(u32 a0, u8 a1, u8 a2);

s8 pp_profile_car_part_get(u32 a0, u8 a1, u8 a2)
{
    {
        return pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/)) + 1860 /*.tab*/ + (u32)(a1 * 16 + a2) * 1u);
    }
}

PPRet pp_thunk_profile_car_part_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_profile_car_part_get(a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_car_part_get = { "profile_car_part_get", 0x800CDA60u, "iii", 'i', 8, pp_thunk_profile_car_part_get, 'g' };
