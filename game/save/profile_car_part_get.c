/*
 * profile_car_part_get — returns one saved part option of a car.
 *
 * Arguments are a profile handle, a car index and an option number. Each car owns a 16-byte entry in the profile's car table (a
 * 4-byte checksum, then 12 option bytes); the function returns the signed option byte (an option of 12 and up reads on into the next
 * car's entry). A byte past the end of the block comes from the next of the four profile bodies, which are contiguous in memory; one
 * past the last body is a fault, as is a handle without a slot or a slot without a data block.
 *
 * ROM: 0x800CDA60 (48 bytes)
 */
#include "native/nat_profile_view.h"

s8 pp_profile_car_part_get(const default_car_t *handle, u8 car, u8 option);

#define CAR_TABLE_OFFSET 0x740u   /* where the car table starts in the note image */
#define CAR_FIRST_OPTION 4u       /* the byte after the checksum word of the first entry */
#define CAR_ENTRY_BYTES 16u

s8 pp_profile_car_part_get(const default_car_t *handle, u8 car, u8 option)
{
    const ProfileBlock *block;
    u32 offset = CAR_TABLE_OFFSET + CAR_FIRST_OPTION + (u32)car * CAR_ENTRY_BYTES + option;   /* the byte's offset in the note image */

    if (handle == NULL || handle->object == NULL) {
        pp_fault("profile_car_part_get: no profile slot", 0);
    }
    block = pb_data(handle->object);
    if (offset < sizeof(ProfileBlock)) {
        return (s8)block->cars[offset - CAR_TABLE_OFFSET];
    }
    if (block < &profile_bodies[0] || block >= &profile_bodies[4]) {
        pp_fault("profile_car_part_get: option byte past the profile data", offset);
    }
    {
        u32 body = (u32)(block - &profile_bodies[0]) + offset / (u32)sizeof(ProfileBlock);
        u8 image[sizeof(ProfileBlock)];

        if (body >= 4u) {
            pp_fault("profile_car_part_get: option byte past the profile bodies", offset);
        }
        nat_profile_block_image(&profile_bodies[body], image);
        return (s8)image[offset % (u32)sizeof(ProfileBlock)];
    }
}
