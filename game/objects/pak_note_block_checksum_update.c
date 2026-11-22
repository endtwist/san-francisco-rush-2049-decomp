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
 * Native: the handle is the ProfileOwner chain of native/profile_types.h ending in the loader's NlProfile; the block is NlProfile.session (+1780) and its checksum word
 * session.cs; the fold is nl_pak_block_checksum over the serialized block (the loader's pak_block_checksum). pak_note_mark_dirty still takes the pak note
 * (the object's note_n64 word) and the block as an N64 address: the view carries both (ProfileObject.note_n64, ProfileResource.fields_n64). The thunk writes the profile back.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#undef pak_note_mark_dirty   /* the converted function (save/pak_note_mark_dirty.c), called directly */
void pak_note_mark_dirty_at(PakNoteHandle *h, u32 addr, u32 size);

void pp_pak_note_block_checksum_update(const ProfileOwner *handle);

/* pak_note_block_checksum_update @ 0x800CD748 */
void pp_pak_note_block_checksum_update(const ProfileOwner *handle)
{
    ProfileResource *resource = handle->object->resource;
    NlProfile *profile = resource->fields;
    u8 image[NL_PROFILE_SIZE];

    nl_profile_serialize(profile, image, sizeof image);
    profile->session.cs = nl_pak_block_checksum(image + 0x6F4 + 4, 72);
    pak_note_mark_dirty_at(handle->object->note_n64 != 0 ? (PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, handle->object->note_n64) : NULL,
                           resource->fields_n64 + 1780, 76);
}

PPRet pp_thunk_pak_note_block_checksum_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        const ProfileOwner *owner = nat_profile_owner_view(a[0].v.i);

        pp_pak_note_block_checksum_update(owner);
        nat_profile_store(owner);
    }
    return r;
}
const PPPortInfo pp_info_pak_note_block_checksum_update = { "pak_note_block_checksum_update", 0x800CD748u, "i", 'v', 32, pp_thunk_pak_note_block_checksum_update, 'g' };
