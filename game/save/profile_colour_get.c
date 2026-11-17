/*
 * profile_colour_get — returns the car colour of the current mode block.
 *
 * Takes a profile handle. The mode byte at +71 picks the block: the colour byte
 * is +98 for mode 6, +114 for mode 4, +134 for mode 5 and +78 for any other
 * mode.
 *
 * ROM: 0x800CDDE8 (80 bytes)
 */
#include "pp_rt.h"

u8 pp_profile_colour_get(u32 arg0);

u8 pp_profile_colour_get(u32 arg0)
{
    {
        u32 p;
        p = pp_ld_u32(pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u));
        switch ((s32)pp_ld_u8(p + 71 * 1u))
            {
                case 6:
                    return pp_ld_u8(p + 98 * 1u);
                case 4:
                    return pp_ld_u8(p + 114 * 1u);
                case 5:
                    return pp_ld_u8(p + 134 * 1u);
            }
        return pp_ld_u8(p + 78 * 1u);
    }
}

PPRet pp_thunk_profile_colour_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_profile_colour_get(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_colour_get = { "profile_colour_get", 0x800CDDE8u, "i", 'i', 8, pp_thunk_profile_colour_get, 'g' };
