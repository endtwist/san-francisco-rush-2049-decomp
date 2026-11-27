/*
 * profile_track_option_set — stores one signed-byte setting in a save block and marks it dirty.
 *
 * Takes the profile owner, a setting code (low byte) and a signed byte value. Codes 0x15..0x1F select one of ten option bytes
 * (m_race.opts[0..9]; code 0x19 and codes outside the range do nothing). If the value differs from the stored byte it is stored, the option
 * block of the serialized profile is checksummed into m_race.cs, and the checksummed range is marked dirty in the owner's note image.
 *
 * The cell is the ProfileOwner of native/profile_types.h (slot -> object -> resource -> NlProfile). The checksum is the loader's
 * nl_pak_block_checksum over the serialized profile bytes; the dirty range goes to pak_note_mark_dirty_offset with the object's note handle and
 * the profile address of the chain record.
 *
 * ROM: 0x800B4738 (224 bytes)
 */
#include "native/types.h"
#include "native/profile_types.h"

#define FIRST_OPTION_CODE 0x15       /* setting codes 0x15..0x1F; the code after the fourth option is not stored */
#define SKIPPED_OPTION_CODE 0x19
#define OPTION_CODE_COUNT 11
#define OPTION_BLOCK_OFFSET 0x4C     /* the checksummed option block in the serialized profile */
#define OPTION_BLOCK_SIZE 0x10
#define DIRTY_OFFSET 0x48            /* the dirty range starts at the checksum word */
#define DIRTY_SIZE 0x14

void pak_note_mark_dirty_offset(PakNoteHandle *h, u32 offset, u32 size);   /* save/pak_note_mark_dirty.c: bytes [offset, offset + size) of the note payload */

void profile_track_option_set(const ProfileOwner *owner, u32 code, u32 value)
{
    ProfileObject *object = owner->object;
    ProfileResource *resource = object->resource;
    NlProfile *profile = resource->fields;
    s32 val = (s8)value;
    u32 index = (code & 0xFF) - FIRST_OPTION_CODE;
    u8 *option;
    u8 image[NL_PROFILE_SIZE];

    if (index >= OPTION_CODE_COUNT || index + FIRST_OPTION_CODE == SKIPPED_OPTION_CODE)
        return;
    option = &profile->m_race.opts[index < 4 ? index : index - 1];
    if (val == (s8)*option)
        return;
    *option = (u8)val;
    nl_profile_serialize(profile, image, sizeof image);
    profile->m_race.cs = nl_pak_block_checksum(image + OPTION_BLOCK_OFFSET, OPTION_BLOCK_SIZE);
    pak_note_mark_dirty_offset(object->note, DIRTY_OFFSET, DIRTY_SIZE);
}
