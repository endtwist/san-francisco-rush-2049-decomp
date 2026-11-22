/*
 * unl_engine_unlocked — reads one player's "engine unlocked" flag.
 *
 * Returns the byte at 0x80150ED8 + row * 9 + column (9 engines per player).
 *
 * ROM: 0x800F7604 (28 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

s8 pp_unl_engine_unlocked(s32 row, s32 column);

s8 pp_unl_engine_unlocked(s32 row, s32 column)
{
    if ((u32)row >= 4 || (u32)column >= 9)
        return 0;
    return unlock_engines[row].engine[column];
}

PPRet pp_thunk_unl_engine_unlocked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_unl_engine_unlocked((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_unl_engine_unlocked = { "unl_engine_unlocked", 0x800F7604u, "ii", 'i', 8, pp_thunk_unl_engine_unlocked, 'g' };
