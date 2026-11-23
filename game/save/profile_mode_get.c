/*
 * profile_mode_get — returns the profile's current game-mode byte.
 *
 * Takes a profile handle and returns the profile data's mode, the value that selects which per-mode block the other profile
 * accessors use. A null link is a fault.
 *
 * ROM: 0x800CDED8 (20 bytes)
 */
#include "native/types.h"

u8 pp_profile_mode_get(ProfileRef *profile);

u8 pp_profile_mode_get(ProfileRef *profile)
{
    return profile->slot->next->data->mode;
}
