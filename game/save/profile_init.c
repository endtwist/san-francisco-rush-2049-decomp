/*
 * profile_init — builds a new default profile.
 *
 * Takes a profile handle. Clears the profile slot (keeping its data link) and the profile data, sets the format version byte to 16,
 * writes the default control config with its checksum and copies it to the slot. It then sets the saved part options of all 13 cars
 * to their defaults, writes the 21 general options and, for each of the 19 track indexes (the track index is stepped through 0-18
 * and restored), the 20 per-track options, all from option_default_get. Finally, for every mode value 0-6 it stores car 2 and view
 * 2, and leaves the mode at 0.
 *
 * dc-inline: 0x800B466C
 * ROM: 0x800CCCCC (400 bytes)
 */
#include "native/nat_profile_blk.h"
s8 pp_option_default_get(s32 selector);
void pp_profile_option_set(ProfileRef *handle, u8 selector, s8 value);
void pp_profile_car_set(ProfileRef *handle, u8 value);
void pp_profile_view_set(ProfileRef *handle, u8 value);
void pp_profile_controls_default(s8 *controls);

u32 pp_pak_block_checksum(const u8 *data, u32 size);
void pp_profile_car_parts_default_set(ProfileRef *p, s32 idx);

void pp_profile_init(ProfileRef *h);

void pp_profile_init(ProfileRef *h)
{
    ProfileSlot *slot = h->slot;
    ProfileBlock *data;
    s32 i;
    s8 saved;
    ProfileData *data_link = slot->next;

    memset(slot, 0, sizeof *slot);
    slot->next = data_link;
    data = pb_data(slot);
    memset(data, 0, sizeof *data);
    data->head[12] = 16;
    pp_profile_controls_default((s8 *)data->ctrl);
    data->ctrl[10] = 1;
    data->ctrl_sum = (s32)pp_pak_block_checksum(data->ctrl, 11);
    memcpy(slot->ctrl, data->ctrl, 11);
    for (i = 0; i < 13; i++) {
        pp_profile_car_parts_default_set(h, i);
    }
    for (i = 0; i < 21; i++) {
        pp_profile_option_set(h, (u8)i, (s8)pp_option_default_get(i));
    }
    saved = track_index;
    for (track_index = 0; track_index < 19; track_index = (s8)(track_index + 1)) {
        for (i = 21; i < 41; i++) {
            pp_profile_option_set(h, (u8)i, (s8)pp_option_default_get(i));
        }
    }
    track_index = saved;
    for (data->mode = 0; data->mode < 7; data->mode = (u8)(data->mode + 1)) {
        pp_profile_car_set(h, 2);
        pp_profile_view_set(h, 2);
    }
    data->mode = 0;
}
