/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : profile_car_get
 *   ROM addr : 0x800CDE88   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800CDE88.c (byte-matched; lock src/blob/func_800CDE88.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/profile_car_get.c (see docs/058). */
#include "pp_rt.h"

u8 pp_profile_car_get(u32 a0);

/* profile_car_get @ 0x800CDE88: mechanically ported by port.py */
u8 pp_profile_car_get(u32 a0)
{
    {
        u32 v = pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/));
        switch ((s32)pp_ld_u8(v + 71 /*.mode*/))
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
