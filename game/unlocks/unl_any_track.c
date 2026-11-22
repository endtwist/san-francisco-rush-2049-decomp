/*
 * unl_any_track — tells whether any active player has a track unlocked.
 *
 * Returns 1 when, for any of the num_humans (0x8014A108) players, the track flag idx (0..18, 19 per player at 0x80150DD8)
 * is set, else 0.
 *
 * ROM: 0x800F7644 (88 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

s32 pp_unl_any_track(s32 idx);

s32 pp_unl_any_track(s32 idx)
{
    s32 found = 0;
    s32 i;

    /* UnlockRec is 19 flags, one byte each (track1..track6, dm1..dm8, stunt1..stunt4, obstacle): the flag is picked by number */
    if ((u32)idx >= 19)
        return 0;
    for (i = 0; i < num_humans; i++)
        {
            const u8 (*flags)[19] = (const u8 (*)[19])&unlock_tracks[i];

            if ((*flags)[idx])
                found = 1;
        }
    return found;
}

PPRet pp_thunk_unl_any_track(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_unl_any_track((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_unl_any_track = { "unl_any_track", 0x800F7644u, "i", 'i', 32, pp_thunk_unl_any_track, 'g' };
