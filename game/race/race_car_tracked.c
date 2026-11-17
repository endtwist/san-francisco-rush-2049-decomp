/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_car_tracked
 *   ROM addr : 0x800CF604   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800CF604.c (byte-matched; lock src/blob/func_800CF604.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_car_tracked.c (see docs/058). */
#include "pp_rt.h"

s32 pp_race_car_tracked(s16 arg0);

/* race_car_tracked @ 0x800CF604: mechanically ported by port.py */
s32 pp_race_car_tracked(s16 arg0)
{
    {
        u32 p;
        p = 0x8014A250u + (u32)(arg0 * 2056) * 1u;
        return pp_ld_s8(0x80152B70u + (u32)(arg0 * 952) * 1u) == 0 && pp_ld_s8(p + 1600 * 1u) == 0 && pp_ld_s16(p + 1732 * 1u) == -1 && pp_ld_s8(p + 2027 * 1u) != 0 && pp_ld_s8(p + 2015 * 1u) == 0;
    }
}

PPRet pp_thunk_race_car_tracked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_race_car_tracked((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_car_tracked = { "race_car_tracked", 0x800CF604u, "i", 'i', 32, pp_thunk_race_car_tracked, 'g' };
