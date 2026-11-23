/*
 * player_state_get — returns one player's resource slot state.
 *
 * Reads the state byte (slot +1) of player index's resource slot; the 20-byte
 * slot entries are the table res_slots. It calls res_debug_hook first, which has no
 * effect in this build.
 *
 * Native: the slots are res_slots[] (ResSlot, 20 bytes each, 64 of them); the call to res_debug_hook, an empty function in this
 * build, is dropped.
 *
 * ROM: 0x800AC898 (60 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"

s8 player_state_get(s32 index);

/* player_state_get @ 0x800AC898 */
s8 player_state_get(s32 index)
{
    return res_slots[NAT_IDX(index, 64)].loaded;
}
