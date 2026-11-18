/*
 * results_sort — orders the players for the results screen.
 *
 * Starts the order table 0x80143F54 as 0, 1, 2 and so on for the 0x80151AD0 players. For game mode 4 it bubble-sorts the human players by the key at +20 of the 120-byte records at 0x80152038, largest first, and counts
 * ties with the leader (0x80150B60 and the byte flags 0x80150B68 + i); mode 6 does the same with its own key; the other modes sort by race result.
 *
 * ROM: 0x800F7F3C (1396 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_results_sort(void);

void pp_results_sort(void)
{
    {
        s32 i;
        s32 j;
        s8 a;
        s8 b;
        for (i = 0; i < LD(g_nplayers); i++)
            {
                pp_st_s8(0x80143F54u + (u32)i * 1u, (s8)i);
            }
        if (LD(g_game_mode) == 4)
            {
                s16 ia;
                s16 ib;
                s16 f;
                s16 c;
                for (i = 0; i < LD(g_num_humans) - 1; i++)
                    {
                        for (j = 0; j < LD(g_num_humans) - 1; j++)
                            {
                                a = pp_ld_s8(0x80143F54u + (u32)j * 1u);
                                b = pp_ld_s8(0x80143F54u + (u32)(j + 1) * 1u);
                                ia = LD(cars, a, slot);
                                ib = LD(cars, b, slot);
                                if (LD(stunt_scores, ia, key) < LD(stunt_scores, ib, key))
                                    {
                                        pp_st_s8(0x80143F54u + (u32)(j + 1) * 1u, a);
                                        pp_st_s8(0x80143F54u + (u32)j * 1u, b);
                                    }
                            }
                    }
                for (i = 1; i < LD(g_num_humans); i++)
                    {
                        f = LD(cars, pp_ld_s8(0x80143F54u + 0 * 1u), slot);
                        c = LD(cars, pp_ld_s8(0x80143F54u + (u32)i * 1u), slot);
                        if (LD(stunt_scores, f, key) == LD(stunt_scores, c, key))
                            {
                                pp_st_s32(0x80150B60u, pp_ld_s32(0x80150B60u) + 1);
                                pp_st_s8(0x80150B68u + (u32)i * 1u, 1);
                            }
                    }
            }
        else
            if (LD(g_game_mode) == 6)
                {
                    s16 ia;
                    s16 ib;
                    s16 f;
                    s16 c;
                    for (i = 0; i < LD(g_num_humans) - 1; i++)
                        {
                            for (j = 0; j < LD(g_num_humans) - 1; j++)
                                {
                                    a = pp_ld_s8(0x80143F54u + (u32)j * 1u);
                                    b = pp_ld_s8(0x80143F54u + (u32)(j + 1) * 1u);
                                    ia = LD(cars, a, slot);
                                    ib = LD(cars, b, slot);
                                    if (LD(game_car, ia, pl_3a3) < LD(game_car, ib, pl_3a3))
                                        {
                                            pp_st_s8(0x80143F54u + (u32)(j + 1) * 1u, a);
                                            pp_st_s8(0x80143F54u + (u32)j * 1u, b);
                                        }
                                }
                        }
                    for (i = 0; i < LD(g_num_humans) - 1; i++)
                        {
                            for (j = 0; j < LD(g_num_humans) - 1; j++)
                                {
                                    a = pp_ld_s8(0x80143F54u + (u32)j * 1u);
                                    b = pp_ld_s8(0x80143F54u + (u32)(j + 1) * 1u);
                                    ia = LD(cars, a, slot);
                                    ib = LD(cars, b, slot);
                                    if (LD(team_kills, pp_ld_s8(0x8012E67Cu + (u32)ia * 1u), kills) < LD(team_kills, pp_ld_s8(0x8012E67Cu + (u32)ib * 1u), kills))
                                        {
                                            pp_st_s8(0x80143F54u + (u32)(j + 1) * 1u, a);
                                            pp_st_s8(0x80143F54u + (u32)j * 1u, b);
                                        }
                                }
                        }
                    for (i = 1; i < LD(g_num_humans); i++)
                        {
                            f = LD(cars, pp_ld_s8(0x80143F54u + 0 * 1u), slot);
                            c = LD(cars, pp_ld_s8(0x80143F54u + (u32)i * 1u), slot);
                            if (LD(game_car, f, pl_3a3) == LD(game_car, c, pl_3a3))
                                {
                                    pp_st_s32(0x80150B60u, pp_ld_s32(0x80150B60u) + 1);
                                    pp_st_s8(0x80150B68u + (u32)i * 1u, 1);
                                }
                        }
                }
            else
                {
                    s16 ia;
                    s16 ib;
                    s16 f;
                    s16 c;
                    for (i = 0; i < LD(g_num_humans) - 1; i++)
                        {
                            for (j = 0; j < LD(g_num_humans) - 1; j++)
                                {
                                    a = pp_ld_s8(0x80143F54u + (u32)j * 1u);
                                    b = pp_ld_s8(0x80143F54u + (u32)(j + 1) * 1u);
                                    ia = LD(cars, a, slot);
                                    ib = LD(cars, b, slot);
                                    if (LD(game_car, ib, place) < LD(game_car, ia, place))
                                        {
                                            pp_st_s8(0x80143F54u + (u32)(j + 1) * 1u, a);
                                            pp_st_s8(0x80143F54u + (u32)j * 1u, b);
                                        }
                                }
                        }
                    for (i = 1; i < LD(g_num_humans); i++)
                        {
                            f = LD(cars, pp_ld_s8(0x80143F54u + 0 * 1u), slot);
                            c = LD(cars, pp_ld_s8(0x80143F54u + (u32)i * 1u), slot);
                            if (LD(game_car, f, place) == LD(game_car, c, place))
                                {
                                    pp_st_s32(0x80150B60u, pp_ld_s32(0x80150B60u) + 1);
                                    pp_st_s8(0x80150B68u + (u32)i * 1u, 1);
                                }
                        }
                }
    }
}

PPRet pp_thunk_results_sort(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_sort();
    return r;
}
const PPPortInfo pp_info_results_sort = { "results_sort", 0x800F7F3Cu, "", 'v', 32, pp_thunk_results_sort, 'g' };
