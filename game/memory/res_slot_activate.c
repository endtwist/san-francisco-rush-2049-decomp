/*
 * res_slot_activate — marks a resource slot active.
 *
 * Calls res_debug_hook, then pp_heap_block_use_count_adjust(data, 0) on the slot's data word
 * (+12), which for a block with no owner slot bumps the lock count so
 * heap_compact leaves the block alone, and sets the slot's active byte (+2).
 * The file includes a private copy of res_debug_hook.
 *
 * ROM: 0x8009638C (92 bytes)
 * Native: the slot index is checked against the table's 64 entries; the empty debug hook (res_debug_hook @ 0x80096288) is dropped; the use-count adjust stays a registry call on the data word.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);

void pp_res_slot_activate(s32 index);

/* Marks resource slot `index` active and adjusts the use count of its data block (heap_block_use_count_adjust with 0). */
void pp_res_slot_activate(s32 index)
{
    ResSlot *slot = &NAT_AT(arr_80156D38, index);
    pp_heap_block_use_count_adjust(nat_map_host(slot->p0C), 0);
    slot->active = 1;
}
