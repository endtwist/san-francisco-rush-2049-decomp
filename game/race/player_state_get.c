/*
 * player_state_get — returns one player's resource slot state.
 *
 * Reads the state byte (slot +1) of player index's resource slot; the 20-byte
 * slot entries are the table res_slots. It calls res_debug_hook first, which has no
 * effect in this build.
 *
 * Native: the slots are res_slots[] (ResSlot, 20 bytes each, 64 of them); the call to res_debug_hook, an empty function in this
 * build, is dropped. An index past the 64 slots reads what the original's address names there (ARRAY_AT).
 *
 * ROM: 0x800AC898 (60 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

s8 player_state_get(s32 index);

s8 player_state_get(s32 index)
{
    return ARRAY_AT(res_slots, index).loaded;
}
