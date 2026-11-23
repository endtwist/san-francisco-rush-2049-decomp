/*
 * profile_track_set — stores the track for a game mode and makes it the current mode.
 *
 * Arguments are a profile handle, a mode selector and a track value. The mode group is the race group for selectors 0-2, the battle
 * group for 6, the stunt group for 4 and the other group for 5; other selectors return at once. If the group's track byte differs it
 * is written, the group's checksum word is recomputed (over 16, 12, 16 or 8 bytes) and the group marked dirty in the pak note (20,
 * 16, 20 or 12 bytes, from the checksum word). In every handled case the selector is then stored as the profile's mode with
 * profile_mode_set. A null link is a fault.
 *
 * dc-inline: 0x800A2504, 0x800A1DD4, 0x800CDA90
 * ROM: 0x800CDAE0 (348 bytes)
 */
#include "native/types.h"

void pp_profile_track_set(ProfileRef *handle, s32 selector, u8 value);
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
u32 pp_pak_block_checksum(const u8 *data, u32 size);
void pp_profile_mode_set(ProfileRef *arg0, s32 arg1);

void pp_profile_track_set(ProfileRef *handle, s32 selector, u8 value)
{
    ProfileSlot *slot = handle->slot;
    ProfileBlock *data = slot->next->data;

    switch (selector) {
        case 0:
        case 1:
        case 2:
            if (value == data->a[0]) {
                break;
            }
            data->a[0] = value;
            data->sum_a = pp_pak_block_checksum(data->a, 16);
            pp_pak_note_mark_dirty(slot->note, &data->sum_a, 20);
            break;
        case 6:
            if (value == data->b6[0]) {
                break;
            }
            data->b6[0] = value;
            data->sum_6 = pp_pak_block_checksum(data->b6, 12);
            pp_pak_note_mark_dirty(slot->note, &data->sum_6, 16);
            break;
        case 4:
            if (value == data->b4[0]) {
                break;
            }
            data->b4[0] = value;
            data->sum_4 = pp_pak_block_checksum(data->b4, 16);
            pp_pak_note_mark_dirty(slot->note, &data->sum_4, 20);
            break;
        case 5:
            if (value == data->b5[0]) {
                break;
            }
            data->b5[0] = value;
            data->sum_5 = pp_pak_block_checksum(data->b5, 8);
            pp_pak_note_mark_dirty(slot->note, &data->sum_5, 12);
            break;
        default:
            return;
    }
    pp_profile_mode_set(handle, selector);
}
