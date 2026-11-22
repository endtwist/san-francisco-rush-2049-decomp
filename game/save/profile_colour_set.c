/*
 * profile_colour_set — stores the car colour in the profile's current mode block.
 *
 * Takes a profile handle and a colour value. The mode byte at +71 picks the
 * block: the colour byte is +78 for modes 0-3, +98 for mode 6, +114 for mode 4
 * and +134 for mode 5; other modes do nothing. If the byte already holds the
 * value the function returns. Otherwise it writes it, recomputes the block's
 * checksum word (over 16, 12, 16 or 8 bytes) and marks the block dirty in the
 * pak note (20, 16, 20 or 12 bytes).
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44) -> ProfileSlot (data) -> ProfileBlock (the note image, native/nat_profile_blk.h); the checksum is the native pp_pak_block_checksum over the block bytes and the dirty range is the N64 address of the block member, passed with the note handle to pak_note_mark_dirty (a registry call: the harness checks its arguments; a null link or a range outside the note image is a fault).
 *
 *
 * ROM: 0x800CDCAC (316 bytes)
 */

#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"
#undef pak_note_mark_dirty      /* the native function is called directly */
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);
#undef pak_block_checksum    /* the native function (game/save/pak_block_checksum.c) is called directly */

u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_profile_colour_set(ProfileRef *handle, u8 value);

void pp_profile_colour_set(ProfileRef *handle, u8 value)
{
    ProfileSlot *slot = handle->slot;
    ProfileBlock *data = slot->next->data;

    switch ((s32)data->mode) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (value == data->a[2]) {
                return;
            }
            data->a[2] = value;
            data->sum_a = pp_pak_block_checksum(data->a, 16);
            pp_pak_note_mark_dirty(slot->note, &data->sum_a, 20);
            break;
        case 6:
            if (value == data->b6[2]) {
                return;
            }
            data->b6[2] = value;
            data->sum_6 = pp_pak_block_checksum(data->b6, 12);
            pp_pak_note_mark_dirty(slot->note, &data->sum_6, 16);
            break;
        case 4:
            if (value == data->b4[2]) {
                return;
            }
            data->b4[2] = value;
            data->sum_4 = pp_pak_block_checksum(data->b4, 16);
            pp_pak_note_mark_dirty(slot->note, &data->sum_4, 20);
            break;
        case 5:
            if (value == data->b5[2]) {
                return;
            }
            data->b5[2] = value;
            data->sum_5 = pp_pak_block_checksum(data->b5, 8);
            pp_pak_note_mark_dirty(slot->note, &data->sum_5, 12);
            break;
    }
}

PPRet pp_thunk_profile_colour_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_colour_set((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_colour_set = { "profile_colour_set", 0x800CDCACu, "ii", 'v', 32, pp_thunk_profile_colour_set, 'g' };
