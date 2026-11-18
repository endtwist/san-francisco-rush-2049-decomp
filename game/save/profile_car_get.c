/*
 * profile_car_get — returns the car saved in the profile's current mode block.
 *
 * Takes a profile handle and reads the profile data through the handle's object
 * and resource. The mode byte at +71 picks the block: the car byte is +97 for
 * mode 6, +113 for mode 4, +133 for mode 5 and +77 for any other mode.
 *
 * ROM: 0x800CDE88 (80 bytes)
 */
#include "pp_rt.h"
#include "records.h"

u8 pp_profile_car_get(u32 a0);

u8 pp_profile_car_get(u32 a0)
{
    {
        u32 v = pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/));
        switch ((s32)LDR(ghost_47408, v, mode))
            {
                case 6:
                    return pp_ld_u8(v + 97 /*.b97*/);
                case 4:
                    return pp_ld_u8(v + 113 /*.b113*/);
                case 5:
                    return pp_ld_u8(v + 133 /*.b133*/);
                default:
                    return pp_ld_u8(v + 77 /*.b77*/);
            }
    }
}

PPRet pp_thunk_profile_car_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_profile_car_get(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_car_get = { "profile_car_get", 0x800CDE88u, "i", 'i', 8, pp_thunk_profile_car_get, 'g' };
