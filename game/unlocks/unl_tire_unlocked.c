/*
 * unl_tire_unlocked — reads one player's "tire unlocked" flag.
 *
 * Returns the byte at 0x80150F00 + row * 5 + column (5 tires per player).
 *
 * ROM: 0x800F75D0 (28 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

s8 pp_unl_tire_unlocked(s32 row, s32 column);

s8 pp_unl_tire_unlocked(s32 row, s32 column)
{
    if ((u32)row >= 4 || (u32)column >= 5)
        return 0;
    return unlock_tires[row].tire[column];
}

PPRet pp_thunk_unl_tire_unlocked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_unl_tire_unlocked((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_unl_tire_unlocked = { "unl_tire_unlocked", 0x800F75D0u, "ii", 'i', 8, pp_thunk_unl_tire_unlocked, 'g' };
