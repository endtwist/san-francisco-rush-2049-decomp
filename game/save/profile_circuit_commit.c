/*
 * profile_circuit_commit — refreshes the checksum of one circuit record.
 *
 * Arguments are a profile handle and a record kind. The 28-byte circuit record of that kind gets its leading checksum word
 * recomputed over the 24 bytes that follow, and the whole record is marked dirty in the pak note. A null link or a range outside the
 * note image is a fault.
 *
 * ROM: 0x800CD6E0 (104 bytes)
 */

#include "native/nat_profile_blk.h"
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);

u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_profile_circuit_commit(ProfileRef *handle, u8 kind);

void pp_profile_circuit_commit(ProfileRef *handle, u8 kind)
{
    ProfileSlot *slot = handle->slot;
    ProfileBlock *data = slot->next->data;
    u8 *record = pb_at(data, 1668 + (u32)(kind * 28), 28);

    pb_put32(record, pp_pak_block_checksum(record + 4, 24));
    pp_pak_note_mark_dirty(slot->note, record, 28);
}
