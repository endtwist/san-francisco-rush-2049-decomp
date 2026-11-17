/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_car_snapshot
 *   ROM addr : 0x800D4D84   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800D4D84.c (byte-matched; lock src/blob/func_800D4D84.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_car_snapshot.c (see docs/058). */
#include "pp_rt.h"

void pp_race_car_snapshot(s32 arg0, s32 arg1);

/* race_car_snapshot @ 0x800D4D84: mechanically ported by port.py */
void pp_race_car_snapshot(s32 arg0, s32 arg1)
{
    {
        f32 temp_f0;
        u32 p;
        p = (u32)(arg0 * 2056) * 1u + 0x8014A250u;
        temp_f0 = pp_ld_f32(p + 2036 * 1u);
        pp_st_f32(p + 1844 * 1u, pp_ld_f32(p + 532 * 1u));
        pp_st_f32(p + 1848 * 1u, pp_ld_f32(p + 536 * 1u));
        pp_st_f32(p + 1852 * 1u, pp_ld_f32(p + 540 * 1u));
        pp_st_f32(p + 1856 * 1u, pp_ld_f32(p + 544 * 1u) * temp_f0);
        pp_st_f32(p + 1860 * 1u, pp_ld_f32(p + 548 * 1u) * temp_f0);
        pp_st_f32(p + 1864 * 1u, pp_ld_f32(p + 552 * 1u) * temp_f0);
        pp_st_f32(p + 1868 * 1u, pp_ld_f32(p + 556 * 1u));
        pp_st_f32(p + 1872 * 1u, pp_ld_f32(p + 560 * 1u));
        pp_st_f32(p + 1876 * 1u, pp_ld_f32(p + 564 * 1u));
    }
}

PPRet pp_thunk_race_car_snapshot(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_car_snapshot((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_race_car_snapshot = { "race_car_snapshot", 0x800D4D84u, "ii", 'v', 32, pp_thunk_race_car_snapshot, 'g' };
