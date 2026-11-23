/*
 * profile_track_get — returns the track saved for a game mode.
 *
 * Arguments are a profile handle and a mode. The track is read from the battle block for mode 6, the stunt block for mode 4, the
 * other block for mode 5 and the race block for any other mode.
 *
 * ROM: 0x800CDC3C (112 bytes)
 */
#include "native/profile_types.h"

u8 profile_track_get(const ProfileOwner *a0, s32 mode);

u8 profile_track_get(const ProfileOwner *a0, s32 mode)
{
    const NlProfile *p = a0->object->resource->fields;

    switch (mode) {
    case 6:
        return p->m_battle.track;
    case 4:
        return p->m_stunt.track;
    case 5:
        return p->m_other.track;
    default:
        return p->m_race.track;
    }
}
