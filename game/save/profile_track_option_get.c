/*
 * profile_track_option_get — reads one per-track option from the +80 table.
 *
 * Arguments are a profile handle, an option selector and a mode (unused). The
 * selectors 21-24 and 26-31 read the signed bytes at profile data +80 through +89
 * in order; any other selector gives 0.
 *
 * ROM: 0x800B4B00 (148 bytes)
 *
 * Native: the handle is a ProfileRef (profile slot -> data cell -> the note block); the ten option bytes are a[4..13] of the race mode group (N64 +80).
 * The option bytes are read as signed bytes, as the original loaded them.
 * Never called in the 22 sessions (profile_option_get.c has its own static copy that the game runs): the cases are targeted seeds
 * (tools/native/targeted/r2_b7_profile_track_option_get.py).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"

s8 profile_track_option_get(const ProfileRef *handle, u8 selector, s32 mode);

s8 profile_track_option_get(const ProfileRef *handle, u8 selector, s32 mode)
{
    const ProfileBlock *p = handle->slot->next->data;
    s32 option;

    (void)mode;
    switch ((s32)selector) {
    case 21: case 22: case 23: case 24:
        option = selector - 21;
        break;
    case 26: case 27: case 28: case 29: case 30: case 31:
        option = selector - 22;
        break;
    default:
        return 0;
    }
    return (s8)p->a[4 + option];                                 /* the option bytes from N64 +80 */
}

PPRet pp_thunk_profile_track_option_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)(s32)profile_track_option_get(nat_profile_owner_view(a[0].v.i), (u8)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_track_option_get = { "profile_track_option_get", 0x800B4B00u, "iii", 'i', 8, pp_thunk_profile_track_option_get, 'g' };
