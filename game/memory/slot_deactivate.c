/*
 * slot_deactivate — marks a resource slot inactive.
 *
 * Calls res_debug_hook, then pp_heap_block_use_count_adjust(data, 1) on the slot's data word
 * (+12), which for a block with no owner slot drops the lock count, and clears
 * the slot's active byte (+2). The file includes a private copy of
 * res_debug_hook.
 *
 * ROM: 0x800AC840 (88 bytes)
 * Native: the slot index is checked against the table's 64 entries; the empty debug hook (res_debug_hook @ 0x80096288) is dropped; the use-count adjust stays a registry call on the data word.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);

void pp_slot_deactivate(s32 index);

/* Marks resource slot `index` inactive and adjusts the use count of its data block (heap_block_use_count_adjust with 1). */
void pp_slot_deactivate(s32 index)
{
    ResSlot *slot = &NAT_AT(arr_80156D38, index);
    pp_heap_block_use_count_adjust(nat_map_host(slot->p0C), 1);
    slot->active = 0;
}

PPRet pp_thunk_slot_deactivate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_slot_deactivate((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_slot_deactivate = { "slot_deactivate", 0x800AC840u, "i", 'v', 32, pp_thunk_slot_deactivate, 'g' };
