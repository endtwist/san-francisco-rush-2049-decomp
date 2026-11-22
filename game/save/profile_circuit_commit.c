/*
 * profile_circuit_commit — refreshes the checksum of one circuit record.
 *
 * Arguments are a profile handle and a record kind. The 28-byte record at
 * +1668 + kind * 28 gets its leading checksum word recomputed over the 24 bytes
 * that follow, and the whole record is marked dirty in the pak note.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44) -> ProfileSlot (data) -> ProfileBlock (the note image, native/nat_profile_blk.h); the checksum is the native pp_pak_block_checksum over the block bytes and the dirty range is the N64 address of the block member, passed with the note handle to pak_note_mark_dirty (a registry call: the harness checks its arguments; a null link or a range outside the note image is a fault).
 *
 *
 * ROM: 0x800CD6E0 (104 bytes)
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

void pp_profile_circuit_commit(ProfileRef *handle, u8 kind);

void pp_profile_circuit_commit(ProfileRef *handle, u8 kind)
{
    ProfileSlot *slot = handle->slot;
    ProfileBlock *data = slot->next->data;
    u8 *record = pb_at(data, 1668 + (u32)(kind * 28), 28);

    pb_put32(record, pp_pak_block_checksum(record + 4, 24));
    pp_pak_note_mark_dirty(slot->note, record, 28);
}

PPRet pp_thunk_profile_circuit_commit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_circuit_commit((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_circuit_commit = { "profile_circuit_commit", 0x800CD6E0u, "ii", 'v', 32, pp_thunk_profile_circuit_commit, 'g' };
