/*
 * profile_mode_get — returns the profile's current game-mode byte.
 *
 * Takes a profile handle and returns the byte at profile data +71, the value that
 * selects which per-mode block the other profile accessors use.
 *
 * ROM: 0x800CDED8 (20 bytes)
 */
#include "pp_rt.h"

u8 pp_profile_mode_get(u32 arg0);

u8 pp_profile_mode_get(u32 arg0)
{
    {
        return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u)) + 71 * 1u);
    }
}

PPRet pp_thunk_profile_mode_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_profile_mode_get(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_mode_get = { "profile_mode_get", 0x800CDED8u, "i", 'i', 8, pp_thunk_profile_mode_get, 'g' };
