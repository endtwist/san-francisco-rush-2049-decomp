/*
 * profile_init — builds a new default profile.
 *
 * Takes a profile handle. Clears the 44-byte object and the 2064-byte profile
 * data, sets byte +12 to 16, writes the default control config at +60 with its
 * checksum at +56 and copies it to the object (+33). It then sets the saved part
 * options of all 13 cars to their defaults, writes the 21 general options and,
 * for each of the 19 track indexes (the track index at 0x8014978C is stepped
 * through 0-18 and restored), the 20 per-track options from option_default_get.
 * Finally, for every mode value 0-6 it stores car 2 and view 2, and leaves the
 * mode byte at +71 at 0.
 * Includes a private copy of profile_car_parts_default_set (ROM 0x800C760C).
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (link +44) -> ProfileData -> ProfileBlock (the note image, native/nat_profile_blk.h).
 * The two clears and the copy of the control config are registry calls with the N64 addresses of the typed objects (memset / memcpy are
 * hosted routines: the harness applies their effect to the members); the checksum is the native pp_pak_block_checksum (dc-inline), the
 * part defaults are profile_car_parts_default_set (the private copy of the ROM is a call of the same function: its profile_car_part_set
 * calls are the ones the original made itself). The control config bytes are the block's ctrl member (byte 10 is the +70 flag).
 *
 * dc-inline: 0x800B466C
 *
 * ROM: 0x800CCCCC (400 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"
s8 pp_option_default_get(s32 selector);
#undef pak_block_checksum    /* the native functions are called directly */
#undef profile_option_set
#undef profile_car_set
#undef profile_view_set
#undef profile_controls_default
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
    slot->next = data_link;      /* the original cleared the first 44 bytes: every member but the data link */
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

PPRet pp_thunk_profile_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_init((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_profile_init = { "profile_init", 0x800CCCCCu, "i", 'v', 32, pp_thunk_profile_init, 'g' };
