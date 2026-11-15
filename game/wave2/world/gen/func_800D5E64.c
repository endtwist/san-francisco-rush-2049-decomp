/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_800D5E64   ROM addr : 0x800D5E64   size: 584 bytes
 *   source   : cloud/work/frontier/w10g/best_times_display/best.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_800D5E64.c. */
#include "pp_rt.h"

void pp_func_800D5E64(u32 vehicle);

/* func_800D5E64 @ 0x800D5E64: mechanically ported by port.py */
void pp_func_800D5E64(u32 vehicle)
{
    {
        s16 player = (s16)(pp_ld_s16((vehicle + 1990 /*Vehicle2056.player*/)));
        u32 ready;
        u32 state;
        u32 pair;
        s32 i;
        s32 object;
        if (((!pp_ld_s8(0x8010FFC0u)) || ((s32)(pp_ld_s8((vehicle + 1600 /*Vehicle2056.disabled*/))))))
            return;
        (ready = (u32)((0x8010FFC4u + (u32)(player) * 1u)));
        (state = (u32)((0x80140420u + (u32)(player) * 84u)));
        pp_st_u32((state + 0 /*Player84.definition*/), (0x8010FD80u + (u32)(pp_ld_s8((vehicle + 12 /*Vehicle2056.category*/))) * 64u));
        for (((i = (s32)(0)), (pair = (u32)((state + 4 /*Player84.pair*/)))); (i < 2); ((i++), ({ u32 _o = pair; pair += 20u; _o; })))
            {
                pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)(pair)));
                (object = (s32)(pp_ld_s32((((pp_ld_u32((state + 0 /*Player84.definition*/)) + 0 /*Definitions64.item*/) + (u32)(i) * 32u) + 0 /*Definition32.object*/))));
                if ((object != (-1)))
                    {
                        if ((((s32)(pp_ld_s8((vehicle + 1996 /*Vehicle2056.mode*/)))) == 2))
                            pp_st_s32((pair + 0 /*State20.handle*/), ((s32)(pp_call_i(0x800D5C90u, "iiiifff", "high_scores_display", 7, pp_ai((u32)(((u32)(object)))), pp_ai((u32)(((u32)(player)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u8)(0)))), pp_af(0x0.0p+0f), pp_af(0x0.0p+0f), pp_af(0x0.0p+0f)))));
                        else
                            pp_st_s32((pair + 0 /*State20.handle*/), ((s32)(pp_call_i(0x800AED64u, "iiffffiiii", "camera_target_track", 10, pp_ai((u32)(((u32)(0x801141B0u)))), pp_ai((u32)(((u32)(0x801141B0u)))), pp_af(0x1.9000000000000p+8f), pp_af(0x0.0p+0f), pp_af(0x1.0000000000000p+0f), pp_af(0x0.0p+0f), pp_ai((u32)(((u32)(object)))), pp_ai((u32)(((u32)(player)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u32)(128))))))));
                    }
            }
        pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)((state + 64 /*Player84.extra*/))));
        pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)((0x80140640u + (u32)(player) * 20u))));
        if ((((s32)(player)) < 4))
            {
                pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)((((0x801406C0u + (u32)(player) * 60u) + 0 /*States60.values*/) + (u32)(0) * 20u))));
                pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)((((0x801406C0u + (u32)(player) * 60u) + 0 /*States60.values*/) + (u32)(1) * 20u))));
                pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)((((0x801406C0u + (u32)(player) * 60u) + 0 /*States60.values*/) + (u32)(2) * 20u))));
                pp_st_s32((0x80140AE0u + (u32)(player) * 4u), (-1));
                pp_call_v(0x800D5BB0u, "i", "best_times_display", 1, pp_ai((u32)(player)));
                pp_st_s32((0x801407E0u + (u32)(player) * 4u), (-1));
                pp_st_s32((0x801407C0u + (u32)(player) * 4u), (-1));
            }
        pp_st_s8(ready, ((s8)(1)));
    }
}

PPRet pp_thunk_func_800D5E64(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D5E64((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D5E64 = { "func_800D5E64", 0x800D5E64u, "i", 'v', 32, pp_thunk_func_800D5E64, 'g' };
