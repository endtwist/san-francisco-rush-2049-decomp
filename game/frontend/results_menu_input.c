/*
 * results_menu_input — handles the pad on the results menu.
 *
 * On A or B (pressed bits 0 and 1, word 0x8015694C) it consumes the press and acts on the selected row (0x801391E0); the row actions post sound commands and some tear down the race (track_data_release, effect_node_free,
 * poly_pool_reset, split_views_setup_2p_narrow, RemoveBlit). Up (0x400) and down (0x800) move the selection over enabled rows with the cursor sounds (sound 0x28 and 0x27, the button word passed to
 * menu_input_sound_updown), then results_menu_boxes_set refreshes the boxes.
 *
 * ROM: 0x800F87A0 (968 bytes)
 */
#include "pp_rt.h"

void pp_results_menu_input(void);

void pp_results_menu_input(void)
{
    {
        u32 msg;
        s32 buttons;
        buttons = pp_ld_s32(0x8015694Cu);
        if (buttons & 3)
            {
                pp_call_v(0x800B5FC4u, "i", "menu_input_sound_play", 1, pp_ai((u32)buttons));
                switch (pp_ld_s32(0x801391E0u))
                    {
                        case 0:
                            pp_call_v(0x800F857Cu, "i", "results_menu_boxes_set", 1, pp_ai(2));
                        break;
                        case 1:
                            if (pp_ld_s32(0x8014A110u) == 2)
                                {
                                    (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                                    pp_st_u8((msg = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0)) + 2 /*.unk2*/, 1);
                                    (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                                    (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(msg), pp_ai(0));
                                    pp_call_v(0x800B912Cu, "i", "track_data_release", 1, pp_ai((u32)(s32)pp_ld_s8(0x8014978Cu)));
                                    while (pp_ld_u32(0x801391F0u) != 0)
                                        {
                                            pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(pp_ld_u32(0x801391F0u)), pp_ai(1));
                                        }
                                    pp_call_v(0x800B0580u, "", "poly_pool_reset", 0);
                                    pp_st_s16(0x80151AD0u, 1);
                                    (s32)pp_call_i(0x800A6BE4u, "i", "split_views_setup_2p_narrow", 1, pp_ai(1));
                                    if (pp_ld_s32(0x801541A4u) != 0)
                                        {
                                            pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)pp_ld_s32(0x801541A4u)));
                                            pp_st_s32(0x801541A4u, 0);
                                        }
                                    pp_call_v(0x800F8754u, "", "results_menu_close", 0);
                                    pp_st_s32(0x801174BCu, 262144);
                                    pp_st_s32(0x801174B8u, 4);
                                }
                            else
                                {
                                    pp_call_v(0x800F8754u, "", "results_menu_close", 0);
                                    pp_st_u8(0x80114650u, 1);
                                    (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                                    pp_st_u8((msg = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0)) + 2 /*.unk2*/, 7);
                                    (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                                    (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(msg), pp_ai(0));
                                    pp_call_v(0x800D5A04u, "", "race_teardown", 0);
                                }
                        break;
                        case 2:
                            case 3:
                                case 4:
                                    case 5:
                                        case 6:
                                            (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                        pp_st_u8((msg = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0)) + 2 /*.unk2*/, 1);
                        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(msg), pp_ai(0));
                        pp_call_v(0x800B912Cu, "i", "track_data_release", 1, pp_ai((u32)(s32)pp_ld_s8(0x8014978Cu)));
                        while (pp_ld_u32(0x801391F0u) != 0)
                            {
                                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(pp_ld_u32(0x801391F0u)), pp_ai(1));
                            }
                        pp_call_v(0x800B0580u, "", "poly_pool_reset", 0);
                        pp_st_s16(0x80151AD0u, 1);
                        (s32)pp_call_i(0x800A6BE4u, "i", "split_views_setup_2p_narrow", 1, pp_ai(1));
                        if (pp_ld_s32(0x801541A4u) != 0)
                            {
                                pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)pp_ld_s32(0x801541A4u)));
                                pp_st_s32(0x801541A4u, 0);
                            }
                        if (pp_ld_s32(0x801391E0u) == 2)
                            {
                                pp_st_s32(0x801174BCu, 64);
                            }
                        else
                            if (pp_ld_s32(0x801391E0u) == 3)
                                {
                                    pp_st_s32(0x801174BCu, 128);
                                }
                            else
                                if (pp_ld_s32(0x801391E0u) == 4)
                                    {
                                        pp_st_s32(0x801174BCu, 256);
                                    }
                                else
                                    if (pp_ld_s32(0x801391E0u) == 5)
                                        {
                                            pp_st_s32(0x801174BCu, 16384);
                                        }
                                    else
                                        if (pp_ld_s32(0x801391E0u) == 6)
                                            {
                                                pp_st_s32(0x801174BCu, 16);
                                            }
                        pp_call_v(0x800F8754u, "", "results_menu_close", 0);
                        pp_st_s32(0x801174B8u, 4);
                        break;
                    }
            }
        else
            {
                buttons = pp_ld_s32(0x80149784u);
                if (buttons & 1024)
                    {
                        pp_call_v(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, pp_ai((u32)buttons));   /* ROM: a0 = *(s32 *)0x80149784 */
                        do
                            {
                                if (({ u32 _t1 = 0x801391E0u; s32 _o = pp_ld_s32(_t1); s32 _n = _o - 1; pp_st_s32(_t1, _n); _n; }) < 0)
                                    {
                                        pp_st_s32(0x801391E0u, 6);
                                    }
                            }
                        while ((s32)pp_call_i(0x800F84B0u, "i", "results_menu_row_enabled", 1, pp_ai((u32)pp_ld_s32(0x801391E0u))) == 0);
                    }
                else
                    if (buttons & 2048)
                        {
                            pp_call_v(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, pp_ai((u32)buttons));   /* ROM: a0 = *(s32 *)0x80149784 */
                            do
                                {
                                    if (({ u32 _t2 = 0x801391E0u; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _n; }) >= 7)
                                        {
                                            pp_st_s32(0x801391E0u, 0);
                                        }
                                }
                            while ((s32)pp_call_i(0x800F84B0u, "i", "results_menu_row_enabled", 1, pp_ai((u32)pp_ld_s32(0x801391E0u))) == 0);
                        }
            }
    }
}

PPRet pp_thunk_results_menu_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_menu_input();
    return r;
}
const PPPortInfo pp_info_results_menu_input = { "results_menu_input", 0x800F87A0u, "", 'v', 32, pp_thunk_results_menu_input, 'o' };
