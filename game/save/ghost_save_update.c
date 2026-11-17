/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : ghost_save_update
 *   ROM addr : 0x800F1930   size: 980 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/dot_billboard_context_20261005/group/ghost_save_update.c:ghost_save_update (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/save/ghost_save_update.c. */
#include "pp_rt.h"

void pp_ghost_save_update(void);

/* ghost_save_update @ 0x800F1930: mechanically ported by port.py */
void pp_ghost_save_update(void)
{
    {
        s32 finished;
        while (pp_ld_s32(0x80144DA0u) == 1 || (pp_ld_s32(0x80144DA0u) == 2 && pp_ld_s32(0x801461C0u + (u32)pp_ld_s8(0x801460C0u) * 4u) != 0 && pp_ld_s32(0x801461C0u + (u32)pp_ld_s8(0x801460C0u) * 4u) != 1))
            {
                pp_st_s32(0x80144DA0u, pp_ld_s32(0x80144DA0u) - 1);
                if (pp_ld_s32(0x80144DA0u) < 0)
                    pp_st_s32(0x80144DA0u, 3);
            }
        if (pp_ld_s8(0x801460FCu) == 1 && (pp_ld_u32(0x80156944u) & 12288))
            {
                if (pp_ld_u32(0x8015694Cu) & 12288)
                    pp_st_s8(0x80146131u, (s8)!pp_ld_s8(0x80146131u));
            }
        else
            if (pp_ld_s32(0x80144DA0u) == 0 && (pp_ld_u32(0x80156944u) & 12288))
                {
                    if (pp_ld_u32(0x8015694Cu) & 4096)
                        {
                            pp_st_s8(0x801460C0u, (s8)(pp_ld_s8(0x801460C0u) - 1));
                            if (pp_ld_s8(0x801460C0u) < 0)
                                pp_st_s8(0x801460C0u, 3);
                        }
                    else
                        if (pp_ld_u32(0x8015694Cu) & 8192)
                            {
                                pp_st_s8(0x801460C0u, (s8)(pp_ld_s8(0x801460C0u) + 1));
                                if (pp_ld_s8(0x801460C0u) > 3)
                                    pp_st_s8(0x801460C0u, 0);
                            }
                }
            else
                if (pp_ld_u32(0x8015694Cu) & 3072)
                    {
                        if (pp_ld_u32(0x8015694Cu) & 1024)
                            {
                                do
                                    {
                                        pp_st_s32(0x80144DA0u, pp_ld_s32(0x80144DA0u) - 1);
                                        if (pp_ld_s32(0x80144DA0u) < 0)
                                            pp_st_s32(0x80144DA0u, 3);
                                    }
                                while (pp_ld_s32(0x80144DA0u) == 1 || (pp_ld_s32(0x80144DA0u) == 2 && pp_ld_s32(0x801461C0u + (u32)pp_ld_s8(0x801460C0u) * 4u) != 0 && pp_ld_s32(0x801461C0u + (u32)pp_ld_s8(0x801460C0u) * 4u) != 1));
                            }
                        else
                            if (pp_ld_u32(0x8015694Cu) & 2048)
                                {
                                    do
                                        {
                                            pp_st_s32(0x80144DA0u, pp_ld_s32(0x80144DA0u) + 1);
                                            if (pp_ld_s32(0x80144DA0u) > 3)
                                                pp_st_s32(0x80144DA0u, 0);
                                        }
                                    while (pp_ld_s32(0x80144DA0u) == 1 || (pp_ld_s32(0x80144DA0u) == 2 && pp_ld_s32(0x801461C0u + (u32)pp_ld_s8(0x801460C0u) * 4u) != 0 && pp_ld_s32(0x801461C0u + (u32)pp_ld_s8(0x801460C0u) * 4u) != 1));
                                }
                    }
                else
                    if (pp_ld_u32(0x8015694Cu) & 3)
                        {
                            finished = 0;
                            if (pp_ld_s8(0x801460F0u) == 1)
                                {
                                    pp_st_s8(0x801460F0u, 0);
                                }
                            else
                                if (pp_ld_s8(0x801460FCu) == 1)
                                    {
                                        if ((pp_ld_u32(0x8015694Cu) & 2) && pp_ld_s8(0x80146131u) == 1)
                                            {
                                                if ((s32)pp_call_i(0x800CC040u, "iiii", "pak_ghost_save", 4, pp_ai((u32)(s32)pp_ld_s8(0x801460C0u)), pp_ai(pp_ld_u32(0x8014A160u)), pp_ai(pp_ld_u32(0x801461A8u)), pp_ai(0)))
                                                    {
                                                        pp_st_s8(0x80146148u, 1);
                                                    }
                                            }
                                        pp_st_s8(0x801460FCu, 0);
                                    }
                                else
                                    if (pp_ld_s8(0x80146148u) == 1)
                                        {
                                            pp_st_s8(0x80146148u, 0);
                                            finished = 1;
                                        }
                                    else
                                        if ((pp_ld_u32(0x8015694Cu) & 2) && pp_ld_s32(0x80144DA0u) == 2)
                                            {
                                                if (pp_ld_s32(0x801461C0u + (u32)pp_ld_s8(0x801460C0u) * 4u) == 0)
                                                    {
                                                        if ((s32)pp_call_i(0x800CC040u, "iiii", "pak_ghost_save", 4, pp_ai((u32)(s32)pp_ld_s8(0x801460C0u)), pp_ai(pp_ld_u32(0x8014A160u)), pp_ai(pp_ld_u32(0x801461A8u)), pp_ai(0)))
                                                            {
                                                                pp_st_s8(0x80146148u, 1);
                                                            }
                                                    }
                                                else
                                                    if (pp_ld_s32(0x801461C0u + (u32)pp_ld_s8(0x801460C0u) * 4u) == 1)
                                                        {
                                                            pp_st_s8(0x801460FCu, 1);
                                                            pp_st_s8(0x80146131u, 0);
                                                            pp_st_s8(0x80146148u, 0);
                                                        }
                                                    else
                                                        if (pp_ld_s32(0x801461C0u + (u32)pp_ld_s8(0x801460C0u) * 4u) == 2)
                                                            {
                                                                pp_st_s8(0x801460F0u, 1);
                                                            }
                                            }
                            if (pp_ld_s32(0x80144DA0u) == 3)
                                {
                                    (s32)pp_call_i(0x800CC040u, "iiii", "pak_ghost_save", 4, pp_ai((u32)(s32)pp_ld_s8(0x801460C0u)), pp_ai(pp_ld_u32(0x8014A160u)), pp_ai(pp_ld_u32(0x801461A8u)), pp_ai(1));
                                    pp_st_u32(0x801461A8u, 0);
                                    finished = 1;
                                }
                            if (finished == 1)
                                pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(5));
                        }
        pp_call_v(0x800F0F44u, "i", "ghost_record_match", 1, pp_ai((u32)(s32)pp_ld_s8(0x801460C0u)));
    }
}

PPRet pp_thunk_ghost_save_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ghost_save_update();
    return r;
}
const PPPortInfo pp_info_ghost_save_update = { "ghost_save_update", 0x800F1930u, "", 'v', 32, pp_thunk_ghost_save_update, 'g' };
