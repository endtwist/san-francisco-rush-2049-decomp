/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D5524
 *   ROM addr : 0x800D5524   size: 628 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D5524.c (byte-matched; lock src/blob/func_800D5524.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D5524.c (see docs/058). */
#include "pp_rt.h"

static void pp_player_conditional_check(u32 rec, s32 arg1);
void pp_func_800D5524(u32 m);

static /* player_conditional_check @ 0x800D54E0: mechanically ported by port.py */
void pp_player_conditional_check(u32 rec, s32 arg1)
{
    {
        if ((arg1 != 0))
            {
                pp_call_v(0x800BF024u, "i", "results_screen_update", 1, pp_ai((u32)(pp_ld_s32((rec + 0 /*.handle*/)))));
            }
        else
            {
                pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((rec + 0 /*.handle*/)))));
            }
        pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)(rec)));
    }
}

/* func_800D5524 @ 0x800D5524: mechanically ported by port.py */
void pp_func_800D5524(u32 m)
{
    {
        s32 slot = (s32)(((s32)(pp_ld_s16((m + 1990 /*.slot*/)))));
        s32 i;
        if (pp_ld_s8((0x8010FFC4u + (u32)(slot) * 1u)))
            {
                pp_st_s8((0x8010FFC4u + (u32)(slot) * 1u), ((s8)(0)));
                pp_st_s8((0x8010FFCCu + (u32)(slot) * 1u), ((s8)((((slot & 1)) == 0))));
                for ((i = (s32)(0)); (i < 2); (i++))
                    {
                        if (i)
                            {
                            }
                        if ((pp_ld_s32(((((0x80140420u + (u32)(slot) * 84u) + 4 /*.rec*/) + (u32)(i) * 20u) + 0 /*.handle*/)) != (-1)))
                            {
                                pp_player_conditional_check((((0x80140420u + (u32)(slot) * 84u) + 4 /*.rec*/) + (u32)(i) * 20u), (((s32)(pp_ld_s8((m + 1996 /*.unk7CC*/)))) != 2));
                            }
                    }
                if ((pp_ld_s32(((((0x80140420u + (u32)(slot) * 84u) + 4 /*.rec*/) + (u32)(3) * 20u) + 0 /*.handle*/)) != (-1)))
                    {
                        pp_player_conditional_check((((0x80140420u + (u32)(slot) * 84u) + 4 /*.rec*/) + (u32)(3) * 20u), (((s32)(pp_ld_s8((m + 1996 /*.unk7CC*/)))) != 2));
                    }
                pp_player_conditional_check((0x80140640u + (u32)(slot) * 20u), (((s32)(pp_ld_s8((m + 1996 /*.unk7CC*/)))) != 2));
                if ((((s32)(pp_ld_s8((m + 1996 /*.unk7CC*/)))) == 2))
                    {
                        pp_player_conditional_check(((0x801406C0u + (u32)(slot) * 60u) + (u32)(0) * 20u), 0);
                        pp_player_conditional_check(((0x801406C0u + (u32)(slot) * 60u) + (u32)(1) * 20u), 0);
                        pp_player_conditional_check(((0x801406C0u + (u32)(slot) * 60u) + (u32)(2) * 20u), 0);
                        pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((0x80140AE0u + (u32)(slot) * 4u)))));
                        pp_st_s32((0x80140AE0u + (u32)(slot) * 4u), (-1));
                        pp_st_s16((0x80140A08u + (u32)(slot) * 2u), ((s16)(0)));
                        pp_st_f32((0x80140B10u + (u32)(slot) * 4u), 0x0.0p+0f);
                        pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((0x801407E0u + (u32)(slot) * 4u)))));
                        pp_st_s32((0x801407E0u + (u32)(slot) * 4u), (-1));
                        pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((0x801407C0u + (u32)(slot) * 4u)))));
                        pp_st_s32((0x801407C0u + (u32)(slot) * 4u), (-1));
                    }
            }
    }
}

PPRet pp_thunk_func_800D5524(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D5524((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D5524 = { "func_800D5524", 0x800D5524u, "i", 'v', 32, pp_thunk_func_800D5524, 'g' };
