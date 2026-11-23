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

/* unl_any_track @ 0x800F7644. The ROM adds idx to the player's 19-byte record without a range check, so an idx outside 0..18 reads the flag
 * bytes of the neighbouring record; the four records are one run of 76 flag bytes (one byte each, no padding), and a byte past that run is not
 * state of the model (read as clear). */
s32 pp_unl_any_track(s32 idx)
{
    const u8 *flags = (const u8 *)unlock_tracks;
    s32 found = 0;
    s32 i;

    for (i = 0; i < num_humans; i++)
        {
            s32 offset = i * (s32)sizeof(UnlockRec) + idx;

            if (offset >= 0 && offset < (s32)sizeof unlock_tracks && flags[offset])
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
