/*
 * profile_stats_commit — refreshes the checksum of one profile stats block.
 *
 * Arguments are a profile handle and a mode number. The block touched depends on the mode: modes 0-5 and 19-24 a 96-byte track block
 * (checksum word, then 92 bytes; the blocks of 19-24 lie in the second group), 6-13 a 12-byte block (checksum over 8 bytes), 14-17 a
 * 64-byte block (checksum over 60 bytes) and anything else a 24-byte block (checksum over 20 bytes). The checksum is recomputed
 * and the whole block marked dirty in the pak note. A null link or a range outside the note image is a fault.
 *
 * dc-inline: 0x800B466C
 * ROM: 0x800CD8EC (372 bytes)
 */

#include "native/nat_profile_blk.h"
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);

u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_profile_stats_commit(ProfileRef *handle, u8 mode);

void pp_profile_stats_commit(ProfileRef *handle, u8 mode)
{
    ProfileSlot *slot = handle->slot;
    ProfileBlock *data = slot->next->data;
    u32 off;
    u32 len;
    u8 *record;

    if (mode < 6) {
        off = 140 + (u32)(mode * 96);
        len = 96;
    } else if (mode >= 19 && mode < 25) {
        off = (u32)(mode * 96) - 1108;
        len = 96;
    } else if (mode >= 6 && mode < 14) {
        off = 1476 + (u32)(mode * 12);
        len = 12;
    } else if (mode >= 14 && mode < 18) {
        off = 396 + (u32)(mode * 64);
        len = 64;
    } else {
        off = 1212 + (u32)(mode * 24);
        len = 24;
    }
    record = pb_at(data, off, len);
    pb_put32(record, pp_pak_block_checksum(record + 4, len - 4));
    pp_pak_note_mark_dirty(slot->note, record, len);
}
