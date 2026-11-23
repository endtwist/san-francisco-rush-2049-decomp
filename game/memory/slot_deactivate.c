/*
 * slot_deactivate — marks a resource slot inactive.
 *
 * Calls heap_block_use_count_adjust(data, 1) on the slot's data block, which for a block with no
 * owner slot drops the lock count, and clears the slot's active flag. The slot index is checked
 * against the 64 entries of the table. The original first calls the empty res_debug_hook.
 *
 * ROM: 0x800AC840 (88 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);

void pp_slot_deactivate(s32 index);

void pp_slot_deactivate(s32 index)
{
    ResSlot *slot = &NAT_AT(res_slots, index);
    pp_heap_block_use_count_adjust(nat_map_host(slot->p0C), 1);
    slot->active = 0;
}
