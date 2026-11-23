/*
 * profile_car_part_get — returns one saved part option of a car.
 *
 * Arguments are a profile handle, a car index and an option number. Each car
 * owns a 16-byte entry in the profile data starting at +1860 (a 4-byte checksum
 * sits in front of it at +1856); the function returns the signed byte at
 * +1860 + car * 16 + option (an option of 12 and up reads on into the next car's entry).
 *
 * ROM: 0x800CDA60 (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"

s8 pp_profile_car_part_get(const ProfileOwner *owner, u8 car, u8 option);

s8 pp_profile_car_part_get(const ProfileOwner *owner, u8 car, u8 option)
{
    const NlProfile *p = owner->object->resource->fields;       /* slot +0, object +44, handle +0 */
    u32 pos = 4u + (u32)car * 16u + option;                       /* the byte after the car table's start (+1856), 16 bytes a car */
    const NlProfCar *entry = &NAT_AT(p->car, pos / 16u);          /* the car table ends the profile: a byte past it is a fault */
    u32 within = pos % 16u;

    /* an option of 12 or more reads on into the next car's checksum word (big-endian bytes) and options, as the original read the image */
    if (within < 4u)
        return (s8)(entry->cs >> (24 - 8 * within));
    return (s8)entry->opts[within - 4u];
}

PPRet pp_thunk_profile_car_part_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_profile_car_part_get(nat_profile_owner_view(a[0].v.i), (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_car_part_get = { "profile_car_part_get", 0x800CDA60u, "iii", 'i', 8, pp_thunk_profile_car_part_get, 'g' };
