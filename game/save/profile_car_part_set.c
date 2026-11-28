/*
 * profile_car_part_set — stores one saved part option of a car.
 *
 * Arguments are a profile handle, a car index, an option number and a signed value. If the stored option byte already equals the
 * value nothing happens. Otherwise the byte is written, the car's checksum word is recomputed over the 12 option bytes after it
 * (pak_block_checksum) and the car's 16 bytes are marked dirty in the profile's pak note (pak_note_mark_dirty). A null link is a fault; a car
 * or option past the car table names the bytes the original's address names past the block (pb_read / pb_write).
 *
 * ROM: 0x800C7578 (148 bytes)
 */

#include "native/nat_profile_blk.h"
#include "save/pak_note_image.h"

u32 pp_pak_block_checksum(const u8 *data, u32 size);

void pp_profile_car_part_set(ProfileRef *obj, u8 index, u8 field, s8 value)
{
    ProfileSlot *slot = obj->slot;
    ProfileBlock *base = slot->next->data;
    u32 option_off = (u32)(index * 16 + field + 1860);
    u32 car_off = 1856 + (u32)(index * 16);
    u8 option;
    u8 car[16];

    pb_read(base, option_off, &option, 1);
    if ((s8)option != value) {
        option = (u8)value;
        pb_write(base, option_off, &option, 1);
        pb_read(base, car_off, car, 16);
        pb_put32(car, pp_pak_block_checksum(car + 4, 12));
        pb_write(base, car_off, car, 4);
        pak_note_mark_dirty_block(slot->note, base, car_off, 16);
    }
}
