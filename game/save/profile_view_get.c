/*
 * profile_view_get — returns the camera view of the current mode block.
 *
 * Takes a profile handle. The profile's mode picks the block: the battle block for mode 6, the stunt block for mode 4, the other
 * block for mode 5 and the race block for any other mode.
 *
 * ROM: 0x800CDE38 (80 bytes)
 */
#include "native/nat_profile_view.h"

u8 pp_profile_view_get(const ProfileOwner *owner);

u8 pp_profile_view_get(const ProfileOwner *owner)
{
    const NlProfile *p = owner->object->resource->fields;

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
