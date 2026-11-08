/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : track_collision_edge
 *   ROM addr : 0x8009DD18   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/track_collision_edge.c (byte-matched; lock src/blob/track_collision_edge.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/track_collision_edge.c (see docs/058). */
#include "pp_rt.h"

s32 pp_track_collision_edge(u32 arg0, s32 arg1);

/* track_collision_edge @ 0x8009DD18: mechanically ported by port.py */
s32 pp_track_collision_edge(u32 arg0, s32 arg1)
{
    {
        u32 new_var3;
        u32 new_var2;
        s16 temp_v0;
        u32 new_var;
        (new_var2 = (u32)(((u32)(arg0))));
        (new_var2 = (u32)(((u32)(new_var2) + (u32)(0) * 1u)));
        (new_var3 = (u32)(((u32)(arg0))));
        if ((!((pp_ld_s32((((u32)(new_var2)))) & ((256 << ((arg1) & 31)))))))
            {
                return 1;
            }
        (new_var = (u32)(new_var3));
        (temp_v0 = (s16)(pp_ld_s16((((u32)((((u32)(new_var) + (u32)(22) * 1u))))))));
        if ((((((s32)(temp_v0)) >= 0)) && ((((s32)pp_call_i(0x8009DC50u, "ii", "track_collision", 2, pp_ai((u32)(((u32)(((u32)(((((s32)(temp_v0)) * 68))) * 1u + (u32)(((new_var3 = (u32)(((u32)(0x8012E700u))))))))))), pp_ai((u32)(arg1)))) != 0))))
            {
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_track_collision_edge(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_track_collision_edge((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_collision_edge = { "track_collision_edge", 0x8009DD18u, "ii", 'i', 32, pp_thunk_track_collision_edge, 'g' };
