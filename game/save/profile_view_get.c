/*
 * profile_view_get — returns the camera view of the current mode block.
 *
 * Takes a profile handle. The mode byte at +71 picks the block: the view byte is
 * +99 for mode 6, +115 for mode 4, +135 for mode 5 and +79 for any other mode.
 *
 * Native: the handle is the ProfileOwner of native/profile_types.h (slot -> object -> resource -> NlProfile), the type its callers (steady_move_cam) hold;
 * the view byte is `view` of the mode group (m_race, m_battle, m_stunt, m_other).
 *
 * ROM: 0x800CDE38 (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_profile_view.h"

u8 pp_profile_view_get(const ProfileOwner *owner);

u8 pp_profile_view_get(const ProfileOwner *owner)
{
    const NlProfile *p = owner->object->resource->fields;       /* slot +0, object +44, handle +0 */

    switch (p->head.mode) {
    case 6:
        return p->m_battle.view;
    case 4:
        return p->m_stunt.view;
    case 5:
        return p->m_other.view;
    default:
        return p->m_race.view;
    }
}

PPRet pp_thunk_profile_view_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the chain is made from the typed model objects (the handle, its slot and the data block), not read back from the image */
    const ProfileOwner *owner = nat_profile_owner_of((const default_car_t *)nat_obj_at(NAT_SID_default_car_t, a[0].v.i));

    r.i = pp_profile_view_get(owner);
    nat_profile_owner_release(owner);
    return r;
}
const PPPortInfo pp_info_profile_view_get = { "profile_view_get", 0x800CDE38u, "i", 'i', 8, pp_thunk_profile_view_get, 'g' };
