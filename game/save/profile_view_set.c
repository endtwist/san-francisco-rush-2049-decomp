/*
 * profile_view_set — stores the camera view in the profile's current mode block.
 *
 * Takes a profile handle and a view value. The profile's mode picks the group: the race group for modes 0-3, the battle group for
 * mode 6, the stunt group for mode 4 and the other group for mode 5; other modes do nothing. If the group's view byte already holds
 * the value the function returns. Otherwise it writes it, recomputes the group's checksum word (over 16, 12, 16 or 8 bytes) and
 * marks the group dirty in the pak note (20, 16, 20 or 12 bytes, from the checksum word). A null link is a fault.
 *
 * dc-inline: 0x800A2504, 0x800A1DD4
 * ROM: 0x800CC8C8 (316 bytes)
 */
#include "native/types.h"

void pp_profile_view_set(ProfileRef *handle, u8 value);
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_profile_view_set(ProfileRef *handle, u8 value)
{
    ProfileSlot *slot = handle->slot;
    ProfileBlock *data = slot->next->data;

    switch ((s32)data->mode) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (value == data->a[3]) {
                return;
            }
            data->a[3] = value;
            data->sum_a = pp_pak_block_checksum(data->a, 16);
            pp_pak_note_mark_dirty(slot->note, &data->sum_a, 20);
            break;
        case 6:
            if (value == data->b6[3]) {
                return;
            }
            data->b6[3] = value;
            data->sum_6 = pp_pak_block_checksum(data->b6, 12);
            pp_pak_note_mark_dirty(slot->note, &data->sum_6, 16);
            break;
        case 4:
            if (value == data->b4[3]) {
                return;
            }
            data->b4[3] = value;
            data->sum_4 = pp_pak_block_checksum(data->b4, 16);
            pp_pak_note_mark_dirty(slot->note, &data->sum_4, 20);
            break;
        case 5:
            if (value == data->b5[3]) {
                return;
            }
            data->b5[3] = value;
            data->sum_5 = pp_pak_block_checksum(data->b5, 8);
            pp_pak_note_mark_dirty(slot->note, &data->sum_5, 12);
            break;
    }
}
