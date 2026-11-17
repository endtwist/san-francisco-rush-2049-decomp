/*
 * ghost_save_update — per-frame input handling of the ghost save menu.
 *
 * Keeps a selected ghost slot (0x801460C0, 0..3, wrapping) and a selected
 * row (0x80144DA0, 0..3, wrapping). Rows 1, and 2 when the slot's status
 * word (0x801461C0[slot]) is neither 0 nor 1, are skipped. Using the pad
 * words at 0x80156944 and 0x8015694C: bits 0x1000 / 0x2000 move the slot
 * back / forward on row 0, bits 0x0400 / 0x0800 move the row, and bits
 * 0x0003 act on the current row: row 2 calls pak_ghost_save for an empty
 * slot, starts a confirm state (0x801460FC, with a yes/no byte at
 * 0x80146131) for a used one, or raises 0x801460F0; row 3 finishes the
 * save and switches the results screen to mode 5. Ends every frame by
 * calling ghost_record_match for the selected slot.
 *
 * ROM: 0x800F1930 (980 bytes)
 */
#include "pp_rt.h"

void pp_ghost_save_update(void);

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
