/*
 * profile_colour_get — returns the car colour of the current mode block.
 *
 * Takes a profile handle. The profile's mode picks the block: the battle block for mode 6, the stunt block for mode 4, the other
 * block for mode 5 and the race block for any other mode.
 *
 * ROM: 0x800CDDE8 (80 bytes)
 */
#include "native/profile_types.h"

u8 pp_profile_colour_get(const ProfileOwner *owner);

u8 pp_profile_colour_get(const ProfileOwner *owner)
{
    const NlProfile *p = owner->object->resource->fields;

    switch (p->head.mode) {
    case 6:
        return p->m_battle.colour;
    case 4:
        return p->m_stunt.colour;
    case 5:
        return p->m_other.colour;
    default:
        return p->m_race.colour;
    }
}
