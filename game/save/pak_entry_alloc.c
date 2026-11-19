/*
 * pak_entry_alloc — takes a free entry from the pak entry table.
 *
 * Scans the 64 pointer slots at 0x8013F1F8 for a zero one, binds it to
 * the 44-byte entry at 0x8013F390 + index * 44 and returns the address of
 * the slot. If every slot is in use it returns without a value.
 *
 * ROM: 0x800C7200 (256 bytes)
 * Native: the pool is pak_entry_slots[64] (typed pointers to pak_entries[64], heap_types.spec); the allocator returns the slot, the thunk gives its N64 address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

PakEntrySlot *pp_pak_entry_alloc(void);

/* Returns the first free slot of the pool, bound to the entry of its own index. When all 64 slots are in use the original returns without
 * a value; the unconverted port then answers with the address of the last slot, and so does this (no caller can tell: the value is undefined). */
PakEntrySlot *pp_pak_entry_alloc(void)
{
    s32 i;

    for (i = 0; i < 64; i++) {
        if (pak_entry_slots[i].entry == NULL) {
            pak_entry_slots[i].entry = &pak_entries[i];
            return &pak_entry_slots[i];
        }
    }
    return &pak_entry_slots[63];
}

PPRet pp_thunk_pak_entry_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = nat_map_n64(pp_pak_entry_alloc());
    return r;
}
const PPPortInfo pp_info_pak_entry_alloc = { "pak_entry_alloc", 0x800C7200u, "", 'i', 32, pp_thunk_pak_entry_alloc, 'g' };
