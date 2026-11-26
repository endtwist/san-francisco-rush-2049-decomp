/*
 * res_slot_data_get — returns a resource slot's data block.
 *
 * Returns the resource block of the slot (NULL for an empty slot). The slot index is checked against the 64 entries of the table.
 * A caller that keeps the block in an address word of the model (track_blob, music_song_data) turns the pointer into that word where it
 * stores it (nat_map_n64). The original first calls the empty res_debug_hook.
 *
 * ROM: 0x80096298 (60 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat.h"

void *pp_res_slot_data_get(s32 index);

/* The data block of resource slot `index` (the table has 64 slots); NULL when the slot holds no data. */
void *pp_res_slot_data_get(s32 index)
{
    return nat_map_host(NAT_AT(res_slots, index).p0C);
}
