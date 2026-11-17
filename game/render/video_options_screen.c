/*
 * video_options_screen — per-frame handler of the VIDEO options screen.
 *
 * Reads the buttons from the shared pad words (0x8015694C, 0x80149784,
 * 0x80156944) when 0x801174B4 & 0x7C03FFFE is non-zero, otherwise from the
 * current player's. Up and down (0x400, 0x800) move the selected row 0x8011AD44
 * over the visible rows, wrapping from 0 to 3. On rows 0 and 1 left and right
 * (0x1000, 0x2000, with auto-repeat) change the screen position offsets
 * 0x8011AD4C and 0x8011AD50 within -32 to 32, store them as bytes at
 * 0x80146108 + 20 and + 19 and call update_viewport. On row 3 button 2 resets
 * both offsets. Each frame it draws the screen with video_options_draw. When
 * 0x801174B4 & 0x7C0000 is non-zero it also follows the current player's byte at
 * 0x80156CF0 + 16 * player into 0x8011AD6C, calling 0x800B574C when that
 * changes. The screen is left on 0x80157244 (code 4) or 0x8011AD3C (code 16).
 *
 * ROM: 0x800B8C14 (1252 bytes)
 */
#include "pp_rt.h"

static void pp_menu_exit(s32 code);
void pp_video_options_screen(void);

/* menu_exit: closes the screen, then stores `code` at 0x801174B8 when
 * 0x801174B4 & 0x7C03FFFE is non-zero, or else opens the pause panel. No ROM
 * function of its own. */
static
void pp_menu_exit(s32 code)
{
    {
        pp_call_v(0x800B5688u, "", "video_options_exit", 0);
        if (pp_ld_s32(0x801174B4u) & 2080636926)
            pp_st_s32(0x801174B8u, code);
        else
            pp_call_v(0x800B4FB0u, "i", "pause_panel_setup", 1, pp_ai(1));
    }
}

void pp_video_options_screen(void)
{
    {
        u32 p;
        s32 v;
        s32 c;
        s32 btn;
        s32 rep;
        s32 hold;
        s32 pad;
        s32 dz;
        s32 ds;
        s32 e;
        if (pp_ld_s32(0x801174B4u) & 2080636926)
            {
                btn = pp_ld_s32(0x8015694Cu);
                rep = pp_ld_s32(0x80149784u);
                hold = pp_ld_s32(0x80156944u);
            }
        else
            {
                btn = pp_ld_s32(0x80156998u + (u32)pp_ld_s32(0x8015698Cu) * 4u);
                rep = pp_ld_s32(0x80143A00u + (u32)pp_ld_s32(0x8015698Cu) * 4u);
                hold = pp_ld_s32(0x80156978u + (u32)pp_ld_s32(0x8015698Cu) * 4u);
            }
        if (pp_ld_s8(0x8011AD30u) == 0)
            pp_call_v(0x800B8820u, "", "video_options_screen_setup", 0);
        if (pp_ld_s8(0x8011AD54u) == 1)
            {
                if ((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0))
                    {
                        pp_st_s8(0x8011AD54u, 0);
                        pp_st_s8(0x8011AD58u, 1);
                        pp_st_s8(0x8011AD5Cu, 0);
                    }
            }
        else
            if (pp_ld_s8(0x8011AD58u) == 1)
                {
                    if (btn & 7)
                        {
                            pp_call_v(0x800B5FC4u, "i", "menu_input_sound_play", 1, pp_ai((u32)btn));
                            if (btn & 4)
                                pp_st_s8(0x8011AD5Cu, 0);
                            pp_st_s8(0x8011AD58u, 0);
                        }
                    else
                        if (btn & 12288)
                            {
                                pp_call_v(0x800B5F88u, "i", "menu_input_sound_leftright", 1, pp_ai((u32)btn));
                                pp_st_s8(0x8011AD5Cu, (s8)!pp_ld_s8(0x8011AD5Cu));
                            }
                }
            else
                if (btn & 5)
                    {
                        pp_call_v(0x800B5FC4u, "i", "menu_input_sound_play", 1, pp_ai((u32)btn));
                        pp_st_s32(0x8011AD3Cu, 2);
                    }
                else
                    if (hold & 12288)
                        {
                            if (rep & 12288)
                                {
                                    dz = (rep & 4096) ? -1 : 1;
                                    pp_call_v(0x800B5F88u, "i", "menu_input_sound_leftright", 1, pp_ai((u32)btn));
                                    switch (pp_ld_s32(0x8011AD44u))
                                        {
                                            case 0:
                                                pp_st_s32(0x8011AD4Cu, pp_ld_s32(0x8011AD4Cu) + dz);
                                            if (pp_ld_s32(0x8011AD4Cu) < -32)
                                                pp_st_s32(0x8011AD4Cu, -32);
                                            else
                                                if (pp_ld_s32(0x8011AD4Cu) > 32)
                                                    pp_st_s32(0x8011AD4Cu, 32);
                                            pp_st_u8(0x80146108u + 20 * 1u, (u8)pp_ld_s32(0x8011AD4Cu));
                                            pp_call_v(0x80001F2Cu, "ii", "update_viewport", 2, pp_ai((u32)pp_ld_s32(0x8011AD50u)), pp_ai((u32)pp_ld_s32(0x8011AD4Cu)));
                                            break;
                                            case 1:
                                                pp_st_s32(0x8011AD50u, pp_ld_s32(0x8011AD50u) + dz);
                                            if (pp_ld_s32(0x8011AD50u) < -32)
                                                pp_st_s32(0x8011AD50u, -32);
                                            else
                                                if (pp_ld_s32(0x8011AD50u) > 32)
                                                    pp_st_s32(0x8011AD50u, 32);
                                            pp_st_u8(0x80146108u + 19 * 1u, (u8)pp_ld_s32(0x8011AD50u));
                                            pp_call_v(0x80001F2Cu, "ii", "update_viewport", 2, pp_ai((u32)pp_ld_s32(0x8011AD50u)), pp_ai((u32)pp_ld_s32(0x8011AD4Cu)));
                                            break;
                                        }
                                }
                        }
                    else
                        if (btn & 3072)
                            {
                                ds = (btn & 1024) ? -1 : 1;
                                pp_call_v(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, pp_ai((u32)btn));
                                do
                                    {
                                        pp_st_s32(0x8011AD44u, pp_ld_s32(0x8011AD44u) + ds);
                                        if (pp_ld_s32(0x8011AD44u) > 3)
                                            pp_st_s32(0x8011AD44u, 0);
                                        else
                                            if (pp_ld_s32(0x8011AD44u) < 0)
                                                pp_st_s32(0x8011AD44u, 3);
                                    }
                                while ((v = pp_ld_s8(0x8011AD40u + (u32)pp_ld_s32(0x8011AD44u) * 1u)) == 0);
                            }
                        else
                            if (btn & 2)
                                {
                                    if (pp_ld_s32(0x8011AD44u) == 3)
                                        {
                                            pp_st_s32(0x8011AD4Cu, 0);
                                            pp_st_s32(0x8011AD50u, 0);
                                            pp_st_u8(0x80146108u + 19 * 1u, 0);
                                            pp_st_u8(0x80146108u + 20 * 1u, 0);
                                            pp_st_s32(0x8011AD48u, 0);
                                            pp_st_s32(0x80161398u, 0);
                                            pp_call_v(0x80001F2Cu, "ii", "update_viewport", 2, pp_ai(0), pp_ai(0));
                                        }
                                }
        pp_call_v(0x800B59F0u, "", "video_options_draw", 0);
        if (pp_ld_s32(0x801174B4u) & 8126464)
            {
                p = 0x80156CF0u + (u32)pp_ld_s32(0x8015698Cu) * 16u;
                if (!pp_ld_s8(p + 0 /*.b0*/) != pp_ld_s8(0x8011AD6Cu))
                    {
                        pp_st_s8(0x8011AD6Cu, (s8)!pp_ld_s8(p + 0 /*.b0*/));
                        pp_call_v(0x800B574Cu, "", "video_options_title_box_set", 0);
                    }
            }
        if (pp_ld_s8(0x80157244u))
            pp_menu_exit(4);
        else
            if (pp_ld_s32(0x8011AD3Cu))
                pp_menu_exit(16);
    }
}

PPRet pp_thunk_video_options_screen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_screen();
    return r;
}
const PPPortInfo pp_info_video_options_screen = { "video_options_screen", 0x800B8C14u, "", 'v', 32, pp_thunk_video_options_screen, 'g' };
