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
#include "native/array_bounds.h"
#include "native/heap.h"

void *res_slot_data(s32 index);
u32 pp_res_slot_data_get(s32 index);

/* The data block of resource slot `index` (the table has 64 slots); NULL when the slot holds no data. */
void *res_slot_data(s32 index)
{
    return ARRAY_AT(res_slots, index).data;
}

/* The data word of resource slot `index` as the original holds it (the address it gives the slot's block or handle; 0 for a slot that holds no data),
 * for the callers that add it to the words of the resource (lang_text_parse) or keep it. */
u32 pp_res_slot_data_get(s32 index)
{
    const void *data = ARRAY_AT(res_slots, index).data;

    return data != NULL ? heap_payload_origin(data) : 0u;
}
