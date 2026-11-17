/*
 * finish_state_alt — one frame of the post-race results screen.
 *
 * Called by the race state handler while game state bit 0x00800000 is set. On the first
 * frame (byte 0x80114728 == 0) it shows the results menu boxes, selects the first
 * enabled results menu row (0..6, kept at 0x801391E0), creates the menu's blit and
 * sets the byte to 1. Every frame it runs blink_resurrecting_cars. Then, when
 * abort_flag is set, it leaves the screen: it releases the track data, the effect
 * nodes and the polygon pool, removes the blit, clears the screen, sends the sound
 * and audio queue messages, sets gstate_latch to 1 and requests game state 4 in
 * gstate_next. Otherwise, in results mode 1 (word 0x80138870) it runs
 * results_menu_input, and in mode 2 it reselects the resource type and redraws
 * the boxes when a pad edge bit (any_edge & 7) is set.
 *
 * ROM: 0x800F8B70 (556 bytes)
 */
#include "pp_rt.h"

void pp_finish_state_alt(void);

void pp_finish_state_alt(void)
{
    {
        s32 i;
        u32 msg;
        u32 e;
        if (pp_ld_s8(0x80114728u) == 0)
            {
                pp_call_v(0x800F857Cu, "i", "results_menu_boxes_set", 1, pp_ai(1));
                pp_st_s32(0x801391E0u, 0);
                if ((s32)pp_call_i(0x800F84B0u, "i", "results_menu_row_enabled", 1, pp_ai(0)) == 0)
                    {
                        for (; ; )
                            {
                                i = pp_ld_s32(0x801391E0u) + 1;
                                pp_st_s32(0x801391E0u, i);
                                if (i >= 7)
                                    {
                                        pp_st_s32(0x801391E0u, 0);
                                        break;
                                    }
                                if ((s32)pp_call_i(0x800F84B0u, "i", "results_menu_row_enabled", 1, pp_ai((u32)i)) != 0)
                                    {
                                        break;
                                    }
                            }
                    }
                pp_st_s32(0x8011472Cu, (s32)pp_call_i(0x800B37E8u, "iiii", "NewMultiBlit", 4, pp_ai(0), pp_ai(0), pp_ai(0x80114700u), pp_ai(1)));
                pp_st_s8(0x80114728u, 1);
            }
        pp_call_v(0x800CFCA8u, "", "blink_resurrecting_cars", 0);
        if (pp_ld_s8(0x80157244u) != 0)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                msg = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
                pp_st_u8(msg + 2 * 1u, 1);
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(msg), pp_ai(0));
                pp_call_v(0x800B912Cu, "i", "track_data_release", 1, pp_ai((u32)(s32)pp_ld_s8(0x8014978Cu)));
                while ((e = pp_ld_u32(0x801391F0u)) != 0)
                    {
                        pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(e), pp_ai(1));
                    }
                pp_call_v(0x800B0580u, "", "poly_pool_reset", 0);
                pp_st_s16(0x80151AD0u, 1);
                pp_call_v(0x800A6BE4u, "i", "split_views_setup_2p_narrow", 1, pp_ai(1));
                if (pp_ld_s32(0x801541A4u) != 0)
                    {
                        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)pp_ld_s32(0x801541A4u)));
                        pp_st_s32(0x801541A4u, 0);
                    }
                pp_call_v(0x800F7448u, "i", "gfx_fill_screen", 1, pp_ai(1));
                pp_st_s32(0x801174BCu, 1);
                pp_call_v(0x800F8754u, "", "results_menu_close", 0);
                pp_st_s32(0x801174B8u, 4);
            }
        else
            if (pp_ld_s32(0x80138870u) == 1)
                {
                    pp_call_v(0x800F87A0u, "", "results_menu_input", 0);
                }
            else
                if (pp_ld_s32(0x80138870u) == 2)
                    {
                        if (pp_ld_u32(0x8015694Cu) & 7)
                            {
                                pp_call_v(0x800B5FC4u, "i", "menu_input_sound_play", 1, pp_ai(4));
                                pp_call_v(0x800F857Cu, "i", "results_menu_boxes_set", 1, pp_ai(1));
                            }
                    }
    }
}

PPRet pp_thunk_finish_state_alt(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_finish_state_alt();
    return r;
}
const PPPortInfo pp_info_finish_state_alt = { "finish_state_alt", 0x800F8B70u, "", 'v', 32, pp_thunk_finish_state_alt, 'g' };
