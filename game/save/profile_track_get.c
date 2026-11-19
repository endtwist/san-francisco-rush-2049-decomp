/*
 * profile_track_get — returns the track saved for a game mode.
 *
 * Arguments are a profile handle and a mode. The track byte is read from
 * +96 for mode 6, +112 for mode 4, +132 for mode 5 and +76 for any other mode.
 *
 * ROM: 0x800CDC3C (112 bytes)
 *
 * Native: the handle chain is the ProfileOwner / ProfileObject / ProfileResource of native/profile_types.h and ends in the loader's typed
 * profile (NlProfile): the track byte of each mode block is its `track` member (m_battle +96, m_stunt +112, m_other +132, m_race +76).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"

u8 profile_track_get(const ProfileOwner *a0, s32 mode);

u8 profile_track_get(const ProfileOwner *a0, s32 mode)
{
    const NlProfile *p = a0->object->resource->fields;          /* slot +0, object +44, handle +0 */

    switch (mode) {
    case 6:
        return p->m_battle.track;                               /* +96 */
    case 4:
        return p->m_stunt.track;                                /* +112 */
    case 5:
        return p->m_other.track;                                /* +132 */
    default:
        return p->m_race.track;                                 /* +76 */
    }
}

PPRet pp_thunk_profile_track_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = profile_track_get(nat_profile_owner_view(a[0].v.i), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_track_get = { "profile_track_get", 0x800CDC3Cu, "ii", 'i', 8, pp_thunk_profile_track_get, 'g' };
