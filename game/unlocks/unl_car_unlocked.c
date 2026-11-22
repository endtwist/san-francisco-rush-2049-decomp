/*
 * unl_car_unlocked — reads one player's "car unlocked" flag.
 *
 * Returns the byte at 0x80150E30 + row * 13 + col (13 cars per player).
 *
 * ROM: 0x800F7620 (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

s8 pp_unl_car_unlocked(s32 row, s32 col);

s8 pp_unl_car_unlocked(s32 row, s32 col)
{
    if ((u32)row >= 4 || (u32)col >= 13)
        return 0;
    return unlock_cars[row].car[col];
}

PPRet pp_thunk_unl_car_unlocked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_unl_car_unlocked((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_unl_car_unlocked = { "unl_car_unlocked", 0x800F7620u, "ii", 'i', 8, pp_thunk_unl_car_unlocked, 'g' };
