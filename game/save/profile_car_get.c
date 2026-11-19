/*
 * profile_car_get — returns the car saved in the profile's current mode block.
 *
 * Takes a profile handle and reads the profile data through the handle's object
 * and resource. The mode byte at +71 picks the block: the car byte is +97 for
 * mode 6, +113 for mode 4, +133 for mode 5 and +77 for any other mode.
 *
 * ROM: 0x800CDE88 (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"

u8 pp_profile_car_get(const ProfileOwner *owner);

u8 pp_profile_car_get(const ProfileOwner *owner)
{
    const NlProfile *p = owner->object->resource->fields;       /* slot +0, object +44, handle +0 */

    switch (p->head.mode) {                                      /* N64 +71 */
    case 6:
        return p->m_battle.car;                               /* +97 */
    case 4:
        return p->m_stunt.car;                                /* +113 */
    case 5:
        return p->m_other.car;                                /* +133 */
    default:
        return p->m_race.car;                                 /* +77 */
    }
}

PPRet pp_thunk_profile_car_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_profile_car_get(nat_profile_owner_view(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_profile_car_get = { "profile_car_get", 0x800CDE88u, "i", 'i', 8, pp_thunk_profile_car_get, 'g' };
