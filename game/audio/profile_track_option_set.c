/*
 * profile_track_option_set — stores one signed-byte setting in a save block and marks
 * it dirty.
 *
 * Takes a setting code (a0, low byte), a signed byte value (a2) and, in
 * register t0, a pointer to a cell holding the owner pointer. Codes
 * 0x15..0x1F select one of ten byte fields at obj+0x50..obj+0x59 (code
 * 0x19 and codes outside the range do nothing). If the value differs from
 * the stored byte it is stored, the 16-byte block at obj+0x4C is
 * checksummed (ROM 0x800B466C) into the word at obj+0x48, and the 0x14
 * bytes from obj+0x48 are marked dirty in the owner's note image (ROM
 * 0x800A2504).
 * The ROM routine is an internal function of an -O3 inlined group: it
 * takes t0 as a register parameter besides a0 and a2, so this version is
 * written against the disassembly (jump table at 0x80123C38).
 *
 * ROM: 0x800B4738 (224 bytes)
 *
 * Native: the cell is the ProfileOwner of native/profile_types.h (slot -> object -> resource -> NlProfile); the ten bytes at +80 are
 * m_race.opts[0..9] and the checksum word at +72 is m_race.cs. The checksum is the loader's nl_pak_block_checksum over the serialized profile
 * bytes (+0x4C, 16 bytes); the dirty range goes to the native pak_note_mark_dirty with the note handle object and the profile address of
 * the chain record (fields_n64 + 0x48), the thunk writes the changed profile bytes back.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"

void pp_profile_track_option_set(const ProfileOwner *owner, u32 a0, u32 a2);
void pp_pak_note_mark_dirty(PakNoteHandle *h, u32 addr, u32 size);   /* save/pak_note_mark_dirty.c */

void pp_profile_track_option_set(const ProfileOwner *owner, u32 a0, u32 a2)
{
    ProfileObject *object = owner->object;                      /* t9 */
    ProfileResource *resource = object->resource;
    NlProfile *profile = resource->fields;                      /* a3: obj */
    u32 code = a0 & 0xFF;
    s32 val = (s8)a2;                                           /* sll 24 / sra 24 */
    u32 idx = code - 0x15;
    u8 *p;
    u8 image[NL_PROFILE_SIZE];
    if (idx >= 11)
        return;
    switch (idx) {                                              /* jump table @0x80123C38 */
    case 0: p = &profile->m_race.opts[0]; break;
    case 1: p = &profile->m_race.opts[1]; break;
    case 2: p = &profile->m_race.opts[2]; break;
    case 3: p = &profile->m_race.opts[3]; break;
    case 4: return;                                             /* code 0x19 -> epilogue */
    case 5: p = &profile->m_race.opts[4]; break;
    case 6: p = &profile->m_race.opts[5]; break;
    case 7: p = &profile->m_race.opts[6]; break;
    case 8: p = &profile->m_race.opts[7]; break;
    case 9: p = &profile->m_race.opts[8]; break;
    default: p = &profile->m_race.opts[9]; break;
    }
    if (val == (s8)*p)
        return;
    *p = (u8)val;                                               /* delay slot: before the call */
    nl_profile_serialize(profile, image, sizeof image);
    profile->m_race.cs = nl_pak_block_checksum(image + 0x4C, 0x10);
    pp_pak_note_mark_dirty(object->note_n64 != 0 ? (PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, object->note_n64) : NULL,
                           resource->fields_n64 + 0x48, 0x14);
}

PPRet pp_thunk_profile_track_option_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    {
        u32 slot = a[2].v.i;
        u32 obj = nat_peek_u32(slot);
        u32 handle = obj ? nat_peek_u32(obj + 44) : 0;
        u32 fields = handle ? nat_peek_u32(handle) : 0;
        const ProfileOwner *view = nat_profile_owner_view(slot);
        u8 before[NL_PROFILE_SIZE], after[NL_PROFILE_SIZE];
        u32 i;
        ProfileObject *ob = view->object;
        if (ob == NULL || ob->resource == NULL || ob->resource->fields == NULL)
            pp_fault("profile_track_option_set: no profile behind the slot", slot);
        ob->note_n64 = nat_peek_u32(obj + 8);
        ob->resource->fields_n64 = fields;
        nl_profile_serialize(ob->resource->fields, before, sizeof before);
        pp_profile_track_option_set(view, a[0].v.i, a[1].v.i);
        nl_profile_serialize(ob->resource->fields, after, sizeof after);
        for (i = 0; i < NL_PROFILE_SIZE; i += 4)
            if (memcmp(before + i, after + i, 4) != 0)
                nat_poke_u32(fields + i, ((u32)after[i] << 24) | ((u32)after[i + 1] << 16) | ((u32)after[i + 2] << 8) | after[i + 3]);
    }
    return r;
}
const PPPortInfo pp_info_profile_track_option_set = { "profile_track_option_set", 0x800B4738u, "iii", 'v', 32, pp_thunk_profile_track_option_set, 'o' };
