/*
 * unl_any_track — tells whether any active player has a track unlocked.
 *
 * Returns 1 when, for any of the num_humans (0x8014A108) players, the track flag idx (0..18, 19 per player at 0x80150DD8)
 * is set, else 0.
 *
 * ROM: 0x800F7644 (88 bytes)
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_unl_any_track(s32 idx);

s32 pp_unl_any_track(s32 idx)
{
    {
        s32 r = 0;
        s32 i;
        for (i = 0; i < LD(g_num_humans); i++)
            {
                if (pp_ld_s8(0x80150DD8u + (u32)i * 19u + 0 /*.b*/ + (u32)idx * 1u))
                    r = 1;
            }
        return r;
    }
}

PPRet pp_thunk_unl_any_track(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_unl_any_track((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_unl_any_track = { "unl_any_track", 0x800F7644u, "i", 'i', 32, pp_thunk_unl_any_track, 'g' };
