/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : unl_engine_unlocked
 *   ROM addr : 0x800F7604   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F7604.c (byte-matched; lock src/blob/func_800F7604.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/unlocks/unl_engine_unlocked.c (see docs/058). */
#include "pp_rt.h"

s8 pp_unl_engine_unlocked(s32 row, s32 column);

/* unl_engine_unlocked @ 0x800F7604: mechanically ported by port.py */
s8 pp_unl_engine_unlocked(s32 row, s32 column)
{
    {
        return pp_ld_s8(0x80150ED8u + (u32)row * 9u + (u32)column * 1u);
    }
}

PPRet pp_thunk_unl_engine_unlocked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_unl_engine_unlocked((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_unl_engine_unlocked = { "unl_engine_unlocked", 0x800F7604u, "ii", 'i', 8, pp_thunk_unl_engine_unlocked, 'g' };
