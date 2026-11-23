/*
 * res_slot_data_get — returns a resource slot's data word.
 *
 * Returns the data word of the slot. The slot index is checked against the 64 entries of the table.
 * res_slot_data is the typed form (the pointer of the resource block, NULL for an empty slot);
 * pp_res_slot_data_get returns the block's address word for the callers that still keep one
 * (track_blob, the music resource word). The original first calls the empty res_debug_hook.
 *
 * ROM: 0x80096298 (60 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat.h"

void *res_slot_data(s32 index);
u32 pp_res_slot_data_get(s32 index);

/* The data block of resource slot `index` (the table has 64 slots); NULL when the slot holds no data. */
void *res_slot_data(s32 index)
{
    return nat_map_host(NAT_AT(res_slots, index).p0C);
}

/* The data address word of resource slot `index`, for the callers that keep one. */
u32 pp_res_slot_data_get(s32 index)
{
    return NAT_AT(res_slots, index).p0C;
}
