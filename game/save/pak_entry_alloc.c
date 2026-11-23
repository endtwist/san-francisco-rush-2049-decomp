/*
 * pak_entry_alloc — takes a free entry from the pak entry pool.
 *
 * Scans the 64 slots of pak_entry_slots for an empty one, binds it to the pak entry of the same index and returns the slot. When all
 * 64 slots are in use the original returned without a value; here the last slot comes back, and no caller can tell.
 *
 * ROM: 0x800C7200 (256 bytes)
 */
#include "native/types.h"

PakEntrySlot *pp_pak_entry_alloc(void);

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
