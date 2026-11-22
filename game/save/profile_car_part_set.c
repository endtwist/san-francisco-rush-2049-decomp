/*
 * profile_car_part_set — stores one saved part option of a car.
 *
 * Arguments are a profile handle, a car index, an option number and a signed
 * value. If the stored byte at +1860 + car * 16 + option already equals the value
 * nothing happens. Otherwise the byte is written, the car's checksum word at
 * +1856 + car * 16 is recomputed over the 12 option bytes after it
 * (pak_block_checksum) and those 16 bytes are marked dirty in the profile's pak
 * note (pak_note_mark_dirty).
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44) -> ProfileSlot (data) -> ProfileBlock (the note image, native/nat_profile_blk.h); the checksum is the native pp_pak_block_checksum over the block bytes and the dirty range is the N64 address of the block member, passed with the note handle to pak_note_mark_dirty (a registry call: the harness checks its arguments; a null link or a range outside the note image is a fault).
 *
 * dc-inline: 0x800B466C
 *
 * ROM: 0x800C7578 (148 bytes)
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

void pp_profile_car_part_set(ProfileRef *obj, u8 index, u8 field, s8 value);

void pp_profile_car_part_set(ProfileRef *obj, u8 index, u8 field, s8 value)
{
    ProfileSlot *slot = obj->slot;
    ProfileBlock *base = slot->next->data;
    u8 *option = pb_at(base, (u32)(index * 16 + field + 1860), 1);
    u8 *car;

    if ((s8)*option != value) {
        *option = (u8)value;
        car = pb_at(base, 1856 + (u32)(index * 16), 16);
        pb_put32(car, pp_pak_block_checksum(car + 4, 12));
        pp_pak_note_mark_dirty(slot->note, car, 16);
    }
}

PPRet pp_thunk_profile_car_part_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_car_part_set((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (u8)a[1].v.i, (u8)a[2].v.i, (s8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_profile_car_part_set = { "profile_car_part_set", 0x800C7578u, "iiii", 'v', 32, pp_thunk_profile_car_part_set, 'g' };
