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
#include "rom_calls.h"

void pp_results_menu_input(void);

void pp_results_menu_input(void)
{
    {
        u32 msg;
        s32 buttons;
        buttons = pp_ld_s32(0x8015694Cu);
        if (buttons & 3)
            {
                menu_input_sound_play(buttons);
                switch (pp_ld_s32(0x801391E0u))
                    {
                        case 0:
                            results_menu_boxes_set(2);
                        break;
                        case 1:
                            if (pp_ld_s32(0x8014A110u) == 2)
                                {
                                    rom_osRecvMesg(0x80142728u, 0, 1);
                                    pp_st_u8((msg = snd_cmd_alloc()) + 2 /*.unk2*/, 1);
                                    rom_osSendMesg(0x80142728u, 0, 0);
                                    rom_osSendMesg(0x801427A8u, msg, 0);
                                    track_data_release((s32)pp_ld_s8(0x8014978Cu));
                                    while (pp_ld_u32(0x801391F0u) != 0)
                                        {
                                            effect_node_free(pp_ld_u32(0x801391F0u), 1);
                                        }
                                    poly_pool_reset();
                                    pp_st_s16(0x80151AD0u, 1);
                                    split_views_setup_2p_narrow(1);
                                    if (pp_ld_s32(0x801541A4u) != 0)
                                        {
                                            RemoveBlit(pp_ld_s32(0x801541A4u));
                                            pp_st_s32(0x801541A4u, 0);
                                        }
                                    results_menu_close();
                                    pp_st_s32(0x801174BCu, 262144);
                                    pp_st_s32(0x801174B8u, 4);
                                }
                            else
                                {
                                    results_menu_close();
                                    pp_st_u8(0x80114650u, 1);
                                    rom_osRecvMesg(0x80142728u, 0, 1);
                                    pp_st_u8((msg = snd_cmd_alloc()) + 2 /*.unk2*/, 7);
                                    rom_osSendMesg(0x80142728u, 0, 0);
                                    rom_osSendMesg(0x801427A8u, msg, 0);
                                    race_teardown();
                                }
                        break;
                        case 2:
                            case 3:
                                case 4:
                                    case 5:
                                        case 6:
                                            rom_osRecvMesg(0x80142728u, 0, 1);
                        pp_st_u8((msg = snd_cmd_alloc()) + 2 /*.unk2*/, 1);
                        rom_osSendMesg(0x80142728u, 0, 0);
                        rom_osSendMesg(0x801427A8u, msg, 0);
                        track_data_release((s32)pp_ld_s8(0x8014978Cu));
                        while (pp_ld_u32(0x801391F0u) != 0)
                            {
                                effect_node_free(pp_ld_u32(0x801391F0u), 1);
                            }
                        poly_pool_reset();
                        pp_st_s16(0x80151AD0u, 1);
                        split_views_setup_2p_narrow(1);
                        if (pp_ld_s32(0x801541A4u) != 0)
                            {
                                RemoveBlit(pp_ld_s32(0x801541A4u));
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
                        results_menu_close();
                        pp_st_s32(0x801174B8u, 4);
                        break;
                    }
            }
        else
            {
                buttons = pp_ld_s32(0x80149784u);
                if (buttons & 1024)
                    {
                        menu_input_sound_updown(buttons);   /* ROM: a0 = *(s32 *)0x80149784 */
                        do
                            {
                                if (({ u32 _t1 = 0x801391E0u; s32 _o = pp_ld_s32(_t1); s32 _n = _o - 1; pp_st_s32(_t1, _n); _n; }) < 0)
                                    {
                                        pp_st_s32(0x801391E0u, 6);
                                    }
                            }
                        while (results_menu_row_enabled(pp_ld_s32(0x801391E0u)) == 0);
                    }
                else
                    if (buttons & 2048)
                        {
                            menu_input_sound_updown(buttons);   /* ROM: a0 = *(s32 *)0x80149784 */
                            do
                                {
                                    if (({ u32 _t2 = 0x801391E0u; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _n; }) >= 7)
                                        {
                                            pp_st_s32(0x801391E0u, 0);
                                        }
                                }
                            while (results_menu_row_enabled(pp_ld_s32(0x801391E0u)) == 0);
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
