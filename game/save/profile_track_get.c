/*
 * profile_track_get — returns the track saved for a game mode.
 *
 * Arguments are a profile handle and a mode. The track byte is read from
 * +96 for mode 6, +112 for mode 4, +132 for mode 5 and +76 for any other mode.
 *
 * ROM: 0x800CDC3C (112 bytes)
 */
#include "pp_rt.h"

u8 pp_profile_track_get(u32 a0, s32 a1);

u8 pp_profile_track_get(u32 a0, s32 a1)
{
    {
        switch (a1)
            {
                case 6:
                    return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/)) + 96 /*.b96*/);
                case 4:
                    return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/)) + 112 /*.b112*/);
                case 5:
                    return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/)) + 132 /*.b132*/);
                default:
                    return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/)) + 76 /*.b76*/);
            }
    }
}

PPRet pp_thunk_profile_track_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_profile_track_get(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_track_get = { "profile_track_get", 0x800CDC3Cu, "ii", 'i', 8, pp_thunk_profile_track_get, 'g' };
