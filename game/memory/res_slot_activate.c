/*
 * res_slot_activate — marks a resource slot active.
 *
 * Calls heap_block_use_count_adjust(data, 0) on the slot's data block, which for a block with no
 * owner slot bumps the lock count so heap_compact leaves the block alone, and sets the slot's
 * active flag. The slot index is checked against the 64 entries of the table. The original first
 * calls the empty res_debug_hook.
 *
 * ROM: 0x8009638C (92 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);

void pp_res_slot_activate(s32 index);

void pp_res_slot_activate(s32 index)
{
    ResSlot *slot = &NAT_AT(res_slots, index);
    pp_heap_block_use_count_adjust(nat_map_host(slot->p0C), 0);
    slot->active = 1;
}
