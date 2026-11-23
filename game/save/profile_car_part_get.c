/*
 * profile_car_part_get — returns one saved part option of a car.
 *
 * Arguments are a profile handle, a car index and an option number. Each car
 * owns a 16-byte entry in the profile data starting at +1860 (a 4-byte checksum
 * sits in front of it at +1856); the function returns the signed byte at
 * +1860 + car * 16 + option (an option of 12 and up reads on into the next car's entry).
 *
 * ROM: 0x800CDA60 (48 bytes)
 *
 * Native: the handle is the player's profile handle (ProfileRef -> ProfileSlot -> ProfileData -> ProfileBlock), the type its caller (the car
 * select screen) holds as PlayerRec.handle_48; the car table is the `cars` bytes of the block (the 4-byte checksum of an entry and its 12
 * options, big-endian bytes). A byte past the end of the block is the next body of profile_bodies (the four bodies are contiguous in
 * memory), read from the big-endian image of that block; one past the last body is a fault (the original read whatever followed the array).
 * A handle without a slot or a slot without a data block is a fault (the original read through address 0).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"
#include "native/nat_profile_view.h"

s8 pp_profile_car_part_get(const default_car_t *handle, u8 car, u8 option);

#define CAR_TABLE_OFFSET 0x740u   /* the cars member of the block in the note image */
#define CAR_FIRST_OPTION 4u       /* the byte after the checksum word of the first entry */
#define CAR_ENTRY_BYTES 16u

s8 pp_profile_car_part_get(const default_car_t *handle, u8 car, u8 option)
{
    const ProfileBlock *block;
    u32 offset = CAR_TABLE_OFFSET + CAR_FIRST_OPTION + (u32)car * CAR_ENTRY_BYTES + option;   /* the byte's offset from the start of the block */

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

PPRet pp_thunk_profile_car_part_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)(s32)pp_profile_car_part_get((const default_car_t *)nat_obj_at(NAT_SID_default_car_t, a[0].v.i), (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_car_part_get = { "profile_car_part_get", 0x800CDA60u, "iii", 'i', 8, pp_thunk_profile_car_part_get, 'g' };
