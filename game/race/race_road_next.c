/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_road_next
 *   ROM addr : 0x800B9F60   size: 172 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800B9F60.c (byte-matched; lock src/blob/func_800B9F60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_road_next.c (see docs/058). */
#include "pp_rt.h"

void pp_race_road_next(s32 arg0, s32 arg1, u32 arg2, u32 arg3);

/* race_road_next @ 0x800B9F60: mechanically ported by port.py */
void pp_race_road_next(s32 arg0, s32 arg1, u32 arg2, u32 arg3)
{
    {
        u32 r;
        s32 temp_v0;
        u32 new_var;
        u32 g;
        new_var = 1;
        g = 0x801407F0u;
        if (arg0 >= 0)
            {
                temp_v0 = arg0 * 16;
                r = pp_ld_u32(g + 12 /*.recs*/) + (u32)temp_v0 * 1u;
                if ((u32)arg1 + new_var == pp_ld_u16(r + 10 * 1u))
                    {
                        pp_st_s32(arg3, pp_ld_u16(r + 6 * 1u));
                        pp_st_s32(arg2, pp_ld_s8(pp_ld_u32(g + 12 /*.recs*/) + (u32)temp_v0 * 1u + 4 * 1u));
                        return;
                    }
                pp_st_s32(arg3, arg1 + 1);
                pp_st_s32(arg2, arg0);
                return;
            }
        if (pp_ld_u16(g + 0 /*.w0*/) == (u32)arg1 + new_var)
            {
                pp_st_s32(arg3, pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(0x80151CE8u + 2 * 1u) * 80u + 46 * 1u));
            }
        else
            {
                pp_st_s32(arg3, arg1 + 1);
            }
        if (arg2 != 0)
            {
                pp_st_s32(arg2, (s32)-new_var);
            }
    }
}

PPRet pp_thunk_race_road_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_road_next((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_race_road_next = { "race_road_next", 0x800B9F60u, "iiii", 'v', 32, pp_thunk_race_road_next, 'g' };
