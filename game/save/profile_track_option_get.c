/*
 * profile_track_option_get — reads one per-track option from the +80 table.
 *
 * Arguments are a profile handle, an option selector and a mode (unused). The
 * selectors 21-24 and 26-31 read the signed bytes at profile data +80 through +89
 * in order; any other selector gives 0.
 *
 * ROM: 0x800B4B00 (148 bytes)
 *
 * Native: the handle chain (profile_chain.h) has no record types in the model yet; the function walks the typed shapes. Never
 * called in the 22 sessions (profile_option_get.c has its own static copy that the game runs): no recorded cases.
 */
#include "pp_rt.h"
#include "native/nat.h"
#include "save/profile_chain.h"

s8 profile_track_option_get(const ProfileOwner *owner, u8 selector, s32 mode);

s8 profile_track_option_get(const ProfileOwner *owner, u8 selector, s32 mode)
{
    const ProfileFields *fields = owner->object->resource->fields;
    (void)mode;
    switch ((s32)selector) {
    case 21:
        return fields->modeA[0];
    case 22:
        return fields->modeA[1];
    case 23:
        return fields->modeA[2];
    case 24:
        return fields->modeA[3];
    case 26:
        return fields->modeA[4];
    case 27:
        return fields->modeA[5];
    case 28:
        return fields->modeA[6];
    case 29:
        return fields->modeA[7];
    case 30:
        return fields->modeA[8];
    case 31:
        return fields->modeA[9];
    default:
        return 0;
    }
}

PPRet pp_thunk_profile_track_option_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    ProfileOwner w; ProfileObject o; ProfileResource res; ProfileFields f;
    r.i = (u32)(s32)profile_track_option_get(profile_chain_build(a[0].v.i, &w, &o, &res, &f), (u8)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_track_option_get = { "profile_track_option_get", 0x800B4B00u, "iii", 'i', 8, pp_thunk_profile_track_option_get, 'g' };
