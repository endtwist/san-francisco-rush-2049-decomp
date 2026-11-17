/*
 * results_screen_step — per-frame step of the post-race screens.
 *
 * On the first frame (0x801148A4 == 0) it runs results_flow_update, pak_note_scan(1, 0) and visual_objects_update. With the abort flag (0x80157244) set it goes to mode 0. Otherwise it switches on the screen state
 * (0x80140B20): it calls results_standings_text, unlocks_msg_update and GetHighScoreName, and changes mode with results_screen_mode_set; it also uses deadlines (viDeadlinePassed) and button presses.
 *
 * ROM: 0x800F64D4 (976 bytes)
 */
#include "pp_rt.h"

void pp_results_screen_step(void);

void pp_results_screen_step(void)
{
    {
        s32 i;
        s32 flag;
        if (pp_ld_s8(0x801148A4u) == 0)
            {
                pp_call_v(0x800F5F90u, "", "results_flow_update", 0);
                pp_call_v(0x800C813Cu, "ii", "pak_note_scan", 2, pp_ai(1), pp_ai(0));
                pp_call_v(0x800B55FCu, "i", "visual_objects_update", 1, pp_ai(0));
            }
        if (pp_ld_s8(0x80157244u) != 0)
            {
                pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(0));
                return;
            }
        switch (pp_ld_s32(0x80140B20u))
            {
                case 1:
                    pp_call_v(0x800F2718u, "", "unlocks_msg_update", 0);
                break;
                case 2:
                    for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                        {
                            if ((pp_ld_u32(0x8014A118u + (u32)i * 76u + 4 /*Rec76.w4*/) & 3) != 0 || (s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0) != 0)
                                {
                                    pp_call_v(0x800B5FC4u, "i", "menu_input_sound_play", 1, pp_ai(pp_ld_u32(0x8014A118u + (u32)i * 76u + 4 /*Rec76.w4*/)));
                                    pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(3));
                                }
                        }
                break;
                case 3:
                    flag = 1;
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        if (pp_ld_s8(0x80143F18u + (u32)i * 1u) == 1)
                            {
                                pp_call_v(0x800F207Cu, "i", "GetHighScoreName", 1, pp_ai((u32)i));
                                flag = 0;
                            }
                        else
                            if (pp_ld_s32(0x80149418u + (u32)i * 4u) != 0)
                                {
                                    pp_call_v(0x800DC720u, "i", "ui_box_release", 1, pp_ai((u32)pp_ld_s32(0x80149418u + (u32)i * 4u)));
                                    pp_st_s32(0x80149418u + (u32)i * 4u, 0);
                                }
                    }
                if (flag == 1)
                    {
                        if (pp_ld_s32(0x8014A110u) == 2 && pp_ld_s32(0x80140800u) != 0)
                            {
                                pp_call_v(0x800A4AC4u, "i", "res_release_by_id", 1, pp_ai((u32)(pp_ld_s8(0x8014978Cu) + 139)));
                                pp_st_s32(0x801461A8u, (s32)pp_call_i(0x800CC50Cu, "ii", "pak_ghost_compress", 2, pp_ai((u32)pp_ld_s32(0x80140800u)), pp_ai(0x803BA7EBu)));
                                pp_st_s32(0x80140800u, 0);
                                if (pp_ld_s8(0x801148E4u) != 0)
                                    {
                                        pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(4));
                                    }
                                else
                                    {
                                        pp_call_v(0x800CC040u, "iiii", "pak_ghost_save", 4, pp_ai((u32)(s32)pp_ld_s8(0x801460C0u)), pp_ai((u32)pp_ld_s32(0x8014A160u)), pp_ai((u32)pp_ld_s32(0x801461A8u)), pp_ai(1));
                                        pp_st_s32(0x801461A8u, 0);
                                        pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(5));
                                    }
                            }
                        else
                            {
                                pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(5));
                            }
                    }
                break;
                case 4:
                    pp_call_v(0x800C813Cu, "ii", "pak_note_scan", 2, pp_ai(0), pp_ai(0));
                pp_call_v(0x800F1930u, "", "ghost_save_update", 0);
                break;
                case 5:
                    if (pp_ld_s32(0x8014A110u) != 2 && (pp_ld_u32(0x8015694Cu) & 12288) != 0)
                        {
                            pp_call_v(0x800B5F88u, "i", "menu_input_sound_leftright", 1, pp_ai(pp_ld_u32(0x8015694Cu)));
                            if (pp_ld_s8(0x801148D0u) == 0)
                                pp_st_s8(0x801148D0u, 1);
                            else
                                pp_st_s8(0x801148D0u, 0);
                            pp_call_v(0x800F0914u, "", "results_standings_text", 0);
                            pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(15.0f));
                        }
                    else
                        if ((pp_ld_u32(0x8015694Cu) & 3) != 0 || (s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0) != 0)
                            {
                                if (pp_ld_s32(0x8014A110u) != 2 && (s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0) != 0 && pp_ld_s8(0x801148D0u) == 0)
                                    {
                                        pp_st_s8(0x801148D0u, 1);
                                        pp_call_v(0x800F0914u, "", "results_standings_text", 0);
                                        pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(15.0f));
                                    }
                                else
                                    {
                                        pp_call_v(0x800B5FC4u, "i", "menu_input_sound_play", 1, pp_ai(pp_ld_u32(0x8015694Cu)));
                                        pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(0));
                                    }
                            }
                break;
            }
    }
}

PPRet pp_thunk_results_screen_step(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_screen_step();
    return r;
}
const PPPortInfo pp_info_results_screen_step = { "results_screen_step", 0x800F64D4u, "", 'v', 32, pp_thunk_results_screen_step, 'g' };
