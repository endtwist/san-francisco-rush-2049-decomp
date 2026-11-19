/*
 * profile_car_part_get — returns one saved part option of a car.
 *
 * Arguments are a profile handle, a car index and an option number. Each car
 * owns a 16-byte entry in the profile data starting at +1860 (a 4-byte checksum
 * sits in front of it at +1856); the function returns the signed byte at
 * +1860 + car * 16 + option.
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

    /* car[car].opts[option] is N64 +1860 + car * 16 + option. The original read past a car's 12 option bytes into the next entry
     * (and past the 13 entries) for option >= 12 or car >= 13: outside the profile's domain, so a fault here. */
    return (s8)NAT_AT(NAT_AT(p->car, car).opts, option);
}

PPRet pp_thunk_profile_car_part_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_profile_car_part_get(nat_profile_owner_view(a[0].v.i), (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_car_part_get = { "profile_car_part_get", 0x800CDA60u, "iii", 'i', 8, pp_thunk_profile_car_part_get, 'g' };
