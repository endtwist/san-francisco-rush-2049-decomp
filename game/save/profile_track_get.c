/*
 * profile_track_get — returns the track saved for a game mode.
 *
 * Arguments are a profile handle and a mode. The track byte is read from
 * +96 for mode 6, +112 for mode 4, +132 for mode 5 and +76 for any other mode.
 *
 * ROM: 0x800CDC3C (112 bytes)
 *
 * Native: the handle chain (profile_chain.h) has no record types in the model yet; the function walks the typed shapes.
 */
#include "pp_rt.h"
#include "native/nat.h"
#include "save/profile_chain.h"

u8 profile_track_get(const ProfileOwner *a0, s32 mode);

u8 profile_track_get(const ProfileOwner *a0, s32 mode)
{
    const ProfileFields *fields = a0->object->resource->fields;
    switch (mode) {
    case 6:
        return (u8)fields->b96;
    case 4:
        return (u8)fields->b112;
    case 5:
        return (u8)fields->b132;
    default:
        return (u8)fields->b76;
    }
}

PPRet pp_thunk_profile_track_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    ProfileOwner w; ProfileObject o; ProfileResource res; ProfileFields f;
    r.i = profile_track_get(profile_chain_build(a[0].v.i, &w, &o, &res, &f), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_track_get = { "profile_track_get", 0x800CDC3Cu, "ii", 'i', 8, pp_thunk_profile_track_get, 'g' };
