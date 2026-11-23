/*
 * profile_car_get — returns the car saved in the profile's current mode block.
 *
 * Takes a profile handle and reads the profile data through the handle's object and resource. The profile's mode picks the block:
 * the battle block for mode 6, the stunt block for mode 4, the other block for mode 5 and the race block for any other mode.
 *
 * ROM: 0x800CDE88 (80 bytes)
 */
#include "native/profile_types.h"

u8 pp_profile_car_get(const ProfileOwner *owner);

u8 pp_profile_car_get(const ProfileOwner *owner)
{
    const NlProfile *p = owner->object->resource->fields;

    switch (p->head.mode) {
    case 6:
        return p->m_battle.car;
    case 4:
        return p->m_stunt.car;
    case 5:
        return p->m_other.car;
    default:
        return p->m_race.car;
    }
}
