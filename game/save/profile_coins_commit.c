/*
 * profile_coins_commit — refreshes a track block checksum, marks coin flags dirty.
 *
 * Arguments are a profile handle and a mode (track) number. Modes 0-5 and 19-24
 * address a 96-byte race track block (19-24 are folded onto 0-5); modes 14-17
 * address a 64-byte stunt block; other modes do nothing. The block's checksum
 * word is recomputed over its data (92 or 60 bytes) and the checksum byte and the
 * 2-byte flag word 92 (or 60) bytes after it are marked dirty in the pak note.
 * For race blocks the same two ranges are also marked in the block 576 bytes
 * further on.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44) -> ProfileSlot (data) -> ProfileBlock (the note image, native/nat_profile_blk.h); the checksum is the native pp_pak_block_checksum over the block bytes and the dirty range is the N64 address of the block member, passed with the note handle to pak_note_mark_dirty (a registry call: the harness checks its arguments; a null link or a range outside the note image is a fault).
 *
 * dc-inline: 0x800B466C
 *
 * ROM: 0x800CD798 (340 bytes)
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

void pp_profile_coins_commit(ProfileRef *handle, u8 mode);

void pp_profile_coins_commit(ProfileRef *handle, u8 mode)
{
    ProfileSlot *slot = handle->slot;
    ProfileBlock *data = slot->next->data;
    u8 *record;
    u8 *copy;

    if (mode < 6 || (mode >= 19 && mode < 25)) {
        if (mode >= 19) {
            mode = (u8)(mode - 19);
        }
        record = pb_at(data, 140 + (u32)(mode * 96), 96);
        pb_put32(record, pp_pak_block_checksum(record + 4, 92));
        pp_pak_note_mark_dirty(slot->note, record, 1);
        pp_pak_note_mark_dirty(slot->note, record + 92, 2);
        copy = pb_at(data, 716 + (u32)(mode * 96), 96);
        pp_pak_note_mark_dirty(slot->note, copy, 1);
        pp_pak_note_mark_dirty(slot->note, copy + 92, 2);
    } else if (mode >= 14 && mode < 18) {
        record = pb_at(data, 396 + (u32)(mode * 64), 64);
        pb_put32(record, pp_pak_block_checksum(record + 4, 60));
        pp_pak_note_mark_dirty(slot->note, record, 1);
        pp_pak_note_mark_dirty(slot->note, record + 60, 2);
    }
}

PPRet pp_thunk_profile_coins_commit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_coins_commit((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_coins_commit = { "profile_coins_commit", 0x800CD798u, "ii", 'v', 32, pp_thunk_profile_coins_commit, 'g' };
