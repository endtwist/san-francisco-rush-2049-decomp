/*
 * profile_view_get — returns the camera view of the current mode block.
 *
 * Takes a profile handle. The mode byte at +71 picks the block: the view byte is
 * +99 for mode 6, +115 for mode 4, +135 for mode 5 and +79 for any other mode.
 *
 * ROM: 0x800CDE38 (80 bytes)
 */
#include "pp_rt.h"

u8 pp_profile_view_get(u32 arg0);

u8 pp_profile_view_get(u32 arg0)
{
    {
        u32 p;
        p = pp_ld_u32(pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u));
        switch ((s32)pp_ld_u8(p + 71 * 1u))
            {
                case 6:
                    return pp_ld_u8(p + 99 * 1u);
                case 4:
                    return pp_ld_u8(p + 115 * 1u);
                case 5:
                    return pp_ld_u8(p + 135 * 1u);
            }
        return pp_ld_u8(p + 79 * 1u);
    }
}

PPRet pp_thunk_profile_view_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_profile_view_get(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_view_get = { "profile_view_get", 0x800CDE38u, "i", 'i', 8, pp_thunk_profile_view_get, 'g' };
