/*
 * profile_car_part_get — returns one saved part option of a car.
 *
 * Arguments are a profile handle, a car index and an option number. Each car owns a 16-byte entry in the profile's car table (a
 * 4-byte checksum, then 12 option bytes); the function returns the signed option byte. The original indexes the table with no bound: an
 * option of 12 and up reads on into the next car's entry, a byte past the table the bytes that follow it (the next of the four profile
 * bodies, and what lies past the last: ARRAY_AT). A handle without a slot or a slot without a data block is a fault.
 *
 * ROM: 0x800CDA60 (48 bytes)
 */
#include "native/profile_view.h"
#include "native/array_bounds.h"

s8 pp_profile_car_part_get(const ProfileRef *handle, u8 car, u8 option);

#define CAR_FIRST_OPTION 4u       /* the byte after the checksum word of the first entry */
#define CAR_ENTRY_BYTES 16u

s8 pp_profile_car_part_get(const ProfileRef *handle, u8 car, u8 option)
{
    const ProfileBlock *block;

    if (handle == NULL || handle->slot == NULL) {
        pp_fault("profile_car_part_get: no profile slot", 0);
    }
    block = pb_data(handle->slot);
    return (s8)ARRAY_AT(block->cars, CAR_FIRST_OPTION + (u32)car * CAR_ENTRY_BYTES + option);
}
