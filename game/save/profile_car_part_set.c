/*
 * profile_car_part_set — stores one saved part option of a car.
 *
 * Arguments are a profile handle, a car index, an option number and a signed value. If the stored option byte already equals the
 * value nothing happens. Otherwise the byte is written, the car's checksum word is recomputed over the 12 option bytes after it
 * (pak_block_checksum) and the car's 16 bytes are marked dirty in the profile's pak note (pak_note_mark_dirty). A null link or a
 * range outside the note image is a fault.
 *
 * dc-inline: 0x800B466C
 * ROM: 0x800C7578 (148 bytes)
 */

#include "native/nat_profile_blk.h"
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);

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
