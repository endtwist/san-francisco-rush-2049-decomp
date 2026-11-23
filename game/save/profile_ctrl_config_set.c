/*
 * profile_ctrl_config_set — copies a new 11-byte control config into a profile.
 *
 * Takes a profile handle and a pointer to an 11-byte control config. When the handle has profile data and the profile's stored
 * config differs from the new one (memcmp), the new bytes are copied to the handle's slot and to the profile, the config's checksum
 * word is recomputed over them and the checksum word with the config behind it (15 bytes) is marked dirty in the pak note.
 *
 * dc-inline: 0x800B466C, 0x800A2504, 0x800A1DD4
 * ROM: 0x800CCE5C (160 bytes)
 */
#include "native/types.h"

void pp_profile_ctrl_config_set(ProfileRef *arg0, const u8 *controls);
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_profile_ctrl_config_set(ProfileRef *arg0, const u8 *controls)
{
    ProfileSlot *obj = arg0->slot;
    ProfileBlock *p;

    if (obj->next != NULL) {
        p = obj->next->data;
        if (memcmp(&p->ctrl[0], controls, 11) != 0) {
            memcpy(&obj->ctrl[0], controls, 11);
            memcpy(&p->ctrl[0], controls, 11);
            p->ctrl_sum = (s32)pp_pak_block_checksum(&p->ctrl[0], 11);
            pp_pak_note_mark_dirty(obj->note, &p->ctrl_sum, 15);   /* the checksum word and the config behind it */
        }
    }
}
