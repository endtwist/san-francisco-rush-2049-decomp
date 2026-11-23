/*
 * profile_mode_get — returns the profile's current game-mode byte.
 *
 * Takes a profile handle and returns the byte at profile data +71, the value that
 * selects which per-mode block the other profile accessors use.
 *
 * ROM: 0x800CDED8 (20 bytes)
 * Native: the handle chain is typed (ProfileRef -> ProfileSlot -> ProfileSlot -> ProfileBlock, heap_types.spec); the thunk makes the handle variable with nat_obj_at. A null link is a fault (the original read low memory).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_profile_mode_get(ProfileRef *profile);

/* A profile handle is a variable (ProfileRef) that points at a slot record; the slot's link at +44 gives the slot that holds the profile
 * data block, whose byte +71 is the game mode (ProfileSlot / ProfileBlock, heap_types.spec). A null link is a fault (the original read low memory). */
u8 pp_profile_mode_get(ProfileRef *profile)
{
    return profile->slot->next->data->mode;
}
