/*
 * profile_view_set — stores the camera view in the profile's current mode block.
 *
 * Takes a profile handle and a view value. The mode byte at +71 picks the block:
 * the view byte is +79 for modes 0-3, +99 for mode 6, +115 for mode 4 and +135 for
 * mode 5; other modes do nothing. If the byte already holds the value the
 * function returns. Otherwise it writes it, recomputes the block's checksum word
 * (over 16, 12, 16 or 8 bytes) and marks the block dirty in the pak note
 * (20, 16, 20 or 12 bytes).
 * Includes a private copy of pak_block_checksum (ROM 0x800B466C): a running
 * value updated per byte, the byte's low three bits choosing subtract, or,
 * and, xor, multiply, divide or add.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44) -> ProfileSlot (data) -> ProfileBlock (mode +71, the mode groups
 * a / b6 / b4 / b5 with their checksum words sum_a / sum_6 / sum_4 / sum_5); the checksum is the native pp_pak_block_checksum over the group's
 * bytes (game/save/pak_block_checksum.c) and the dirty range is the N64 address of the checksum member. A null link is a fault.
 *
 * dc-inline: 0x800A2504, 0x800A1DD4
 *
 * ROM: 0x800CC8C8 (316 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef pak_note_mark_dirty   /* the native function (game/save/pak_note_mark_dirty.c) is called directly */

void pp_profile_view_set(ProfileRef *handle, u8 value);
void pp_pak_note_mark_dirty(PakNoteHandle *h, u32 addr, u32 size);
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
            pp_pak_note_mark_dirty(slot->note, nat_map_n64(&data->sum_a), 20);
            break;
        case 6:
            if (value == data->b6[3]) {
                return;
            }
            data->b6[3] = value;
            data->sum_6 = pp_pak_block_checksum(data->b6, 12);
            pp_pak_note_mark_dirty(slot->note, nat_map_n64(&data->sum_6), 16);
            break;
        case 4:
            if (value == data->b4[3]) {
                return;
            }
            data->b4[3] = value;
            data->sum_4 = pp_pak_block_checksum(data->b4, 16);
            pp_pak_note_mark_dirty(slot->note, nat_map_n64(&data->sum_4), 20);
            break;
        case 5:
            if (value == data->b5[3]) {
                return;
            }
            data->b5[3] = value;
            data->sum_5 = pp_pak_block_checksum(data->b5, 8);
            pp_pak_note_mark_dirty(slot->note, nat_map_n64(&data->sum_5), 12);
            break;
    }
}

PPRet pp_thunk_profile_view_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_view_set((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_view_set = { "profile_view_set", 0x800CC8C8u, "ii", 'v', 32, pp_thunk_profile_view_set, 'g' };
