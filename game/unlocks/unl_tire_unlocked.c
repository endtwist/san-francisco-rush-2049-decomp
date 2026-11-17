/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : unl_tire_unlocked
 *   ROM addr : 0x800F75D0   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F75D0.c (byte-matched; lock src/blob/func_800F75D0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/unlocks/unl_tire_unlocked.c (see docs/058). */
#include "pp_rt.h"

s8 pp_unl_tire_unlocked(s32 row, s32 column);

/* unl_tire_unlocked @ 0x800F75D0: mechanically ported by port.py */
s8 pp_unl_tire_unlocked(s32 row, s32 column)
{
    {
        return pp_ld_s8(0x80150F00u + (u32)row * 5u + (u32)column * 1u);
    }
}

PPRet pp_thunk_unl_tire_unlocked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_unl_tire_unlocked((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_unl_tire_unlocked = { "unl_tire_unlocked", 0x800F75D0u, "ii", 'i', 8, pp_thunk_unl_tire_unlocked, 'g' };
