/*
 * profile_track_set — stores the track for a game mode and makes it the current mode.
 *
 * Arguments are a profile handle, a mode selector and a track value. The track
 * byte is +76 for selectors 0-2, +96 for 6, +112 for 4 and +132 for 5; other
 * selectors return at once. If the byte differs it is written, the block's
 * checksum word is recomputed (over 16, 12, 16 or 8 bytes) and the block marked
 * dirty in the pak note (20, 16, 20 or 12 bytes). In every handled case the
 * selector is then stored as the profile's mode byte at +71 through
 * profile_mode_set.
 * Includes a private copy of pak_block_checksum (ROM 0x800B466C): a running
 * value updated per byte, the byte's low three bits choosing subtract, or,
 * and, xor, multiply, divide or add.
 *
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44) -> ProfileSlot (data) -> ProfileBlock (mode +71, the mode groups
 * a / b6 / b4 / b5 with their checksum words sum_a / sum_6 / sum_4 / sum_5); the checksum is the native pp_pak_block_checksum over the group's
 * bytes (game/save/pak_block_checksum.c) and the dirty range is the N64 address of the checksum member. A null link is a fault.
 *
 * dc-inline: 0x800A2504, 0x800A1DD4, 0x800CDA90
 *
 * ROM: 0x800CDAE0 (348 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef pak_note_mark_dirty   /* the native function (game/save/pak_note_mark_dirty.c) is called directly */
#undef profile_mode_set     /* the native function (game/objects/profile_mode_set.c) is called directly */

void pp_profile_track_set(ProfileRef *handle, s32 selector, u8 value);
void pp_pak_note_mark_dirty(PakNoteHandle *h, u32 addr, u32 size);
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
            pp_pak_note_mark_dirty(slot->note, nat_map_n64(&data->sum_a), 20);
            break;
        case 6:
            if (value == data->b6[0]) {
                break;
            }
            data->b6[0] = value;
            data->sum_6 = pp_pak_block_checksum(data->b6, 12);
            pp_pak_note_mark_dirty(slot->note, nat_map_n64(&data->sum_6), 16);
            break;
        case 4:
            if (value == data->b4[0]) {
                break;
            }
            data->b4[0] = value;
            data->sum_4 = pp_pak_block_checksum(data->b4, 16);
            pp_pak_note_mark_dirty(slot->note, nat_map_n64(&data->sum_4), 20);
            break;
        case 5:
            if (value == data->b5[0]) {
                break;
            }
            data->b5[0] = value;
            data->sum_5 = pp_pak_block_checksum(data->b5, 8);
            pp_pak_note_mark_dirty(slot->note, nat_map_n64(&data->sum_5), 12);
            break;
        default:
            return;
    }
    pp_profile_mode_set(handle, selector);
}

PPRet pp_thunk_profile_track_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_track_set((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (s32)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_track_set = { "profile_track_set", 0x800CDAE0u, "iii", 'v', 32, pp_thunk_profile_track_set, 'g' };
