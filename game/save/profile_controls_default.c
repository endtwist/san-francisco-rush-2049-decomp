/*
 * profile_controls_default — writes the default 10-entry control config.
 *
 * Stores the ten bytes 1, 2, 19, 9, 15, 16, 14, 8, 13, 7 at the given address.
 * These are button codes; the profile initialiser points it at the profile's
 * control-config area (+60).
 *
 * ROM: 0x800C77C4 (84 bytes)
 */
#include "pp_rt.h"

void pp_profile_controls_default(u32 arg0);

void pp_profile_controls_default(u32 arg0)
{
    {
        pp_st_s8(arg0 + 0 * 1u, 1);
        pp_st_s8(arg0 + 1 * 1u, 2);
        pp_st_s8(arg0 + 2 * 1u, 19);
        pp_st_s8(arg0 + 3 * 1u, 9);
        pp_st_s8(arg0 + 4 * 1u, 15);
        pp_st_s8(arg0 + 5 * 1u, 16);
        pp_st_s8(arg0 + 6 * 1u, 14);
        pp_st_s8(arg0 + 7 * 1u, 8);
        pp_st_s8(arg0 + 8 * 1u, 13);
        pp_st_s8(arg0 + 9 * 1u, 7);
    }
}

PPRet pp_thunk_profile_controls_default(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_controls_default(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_controls_default = { "profile_controls_default", 0x800C77C4u, "i", 'v', 32, pp_thunk_profile_controls_default, 'g' };
