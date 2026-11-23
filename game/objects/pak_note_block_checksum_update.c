/*
 * pak_note_block_checksum_update — rewrites the checksum of a pak note block.
 *
 * Locates the 76-byte block at offset 1780 of the object's resource data,
 * stores the checksum of its 72 payload bytes (from +4) in its first word and
 * marks the 76 bytes dirty with pak_note_mark_dirty. pak_block_checksum folds
 * the bytes into one value with an operation chosen by each byte's low three
 * bits: subtract, or, and, xor, multiply, divide, otherwise add.
 *
 * ROM: 0x800CD748 (80 bytes)  pak_note_block_checksum_update
 * ROM: 0x800B466C  pak_block_checksum
 *
 * Native: the handle is the ProfileRef of the profile (ProfileRef -> ProfileSlot -> ProfileData -> ProfileBlock, the note image: native/nat_profile_blk.h); the block is
 * the 76 bytes at +1780 of the image and its checksum word the first four (big-endian); the fold is pp_pak_block_checksum (save/pak_block_checksum.c). The slot's note
 * (ProfileSlot.note, none for a profile without a pak note) is marked dirty over the block by pp_pak_note_mark_dirty. The thunk takes the handle from the registry address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_pak_note_block_checksum_update(const ProfileRef *handle);

/* pak_note_block_checksum_update @ 0x800CD748 */
void pp_pak_note_block_checksum_update(const ProfileRef *handle)
{
    ProfileSlot *slot = handle->slot;
    u8 *session = pb_at(pb_data(slot), 1780, 76);

    pb_put32(session, pp_pak_block_checksum(session + 4, 72));
    pp_pak_note_mark_dirty(slot->note, session, 76);
}

PPRet pp_thunk_pak_note_block_checksum_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pak_note_block_checksum_update((const ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_pak_note_block_checksum_update = { "pak_note_block_checksum_update", 0x800CD748u, "i", 'v', 32, pp_thunk_pak_note_block_checksum_update, 'g' };
