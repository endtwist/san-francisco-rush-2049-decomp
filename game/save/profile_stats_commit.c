/*
 * profile_stats_commit — refreshes the checksum of one profile stats block.
 *
 * Arguments are a profile handle and a mode number. The block touched depends on
 * the mode: 0-5 and 19-24 a 96-byte track block (checksum word, then 92 bytes; the
 * 19-24 blocks lie in the second group at +716), 6-13 a 12-byte block at
 * +1476 + mode * 12 (checksum over 8 bytes), 14-17 a 64-byte block at
 * +396 + mode * 64 (checksum over 60 bytes) and anything else a 24-byte block at
 * +1212 + mode * 24 (checksum over 20 bytes). The checksum is recomputed and the
 * whole block marked dirty in the pak note.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44) -> ProfileSlot (data) -> ProfileBlock (the note image, native/nat_profile_blk.h); the checksum is the native pp_pak_block_checksum over the block bytes and the dirty range is the N64 address of the block member, passed with the note handle to pak_note_mark_dirty (a registry call: the harness checks its arguments; a null link or a range outside the note image is a fault).
 *
 * dc-inline: 0x800B466C
 *
 * ROM: 0x800CD8EC (372 bytes)
 */

#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"
#undef pak_note_mark_dirty      /* the native function is called directly */
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
#undef pak_block_checksum    /* the native function (game/save/pak_block_checksum.c) is called directly */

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

PPRet pp_thunk_profile_stats_commit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_stats_commit((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_stats_commit = { "profile_stats_commit", 0x800CD8ECu, "ii", 'v', 32, pp_thunk_profile_stats_commit, 'g' };
