/*
 * options_screen_draw — draw callback of the options screen.
 *
 * In list mode (0x80116D0C == 1) it only draws the HUD options list. Otherwise it draws, with font 13 under the text lock, the title and the visible rows with options_row_draw, the CONTROLLER n REMOVED
 * warning and the fade.
 *
 * ROM: 0x8010AEAC (1652 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_options_screen_draw(u32 state);

s32 pp_options_screen_draw(u32 state)
{
    PP_FRAME(_fp, 128);
    {
        s32 index;
        s32 y;
        s16 visible;
        u32 label;
        (void)state;
        if (LD(options_menu.list_mode) == 1)
            {
                options_hud_list_draw();
                return 1;
            }
        text_depth_set(0.0f);
        rom_osRecvMesg(0x801461D0u, 0, 1);
        text_font_set(13);
        rom_osSendMesg(0x801461D0u, 0, 0);
        text_color_set(1);
        if ((LD(g_gstate) & 8126464) && LD(options_menu.controller_removed))
            {
                pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(_fp + 0), pp_ai(0x80121018u), pp_ai((u32)(pp_ld_s32(0x8015698Cu) + 1)), pp_ai(pp_ld_u32(LD(g_lang_strs) + 233 * 4u)));
                text_draw((s16)(160 - ((u32)text_width(_fp + 0, (s16)-1) >> 1)), 10, _fp + 0);
            }
        else
            {
                label = pp_ld_u32(LD(g_lang_strs) + 50 * 4u);
                text_draw((s16)(160 - ((u32)text_width(label, (s16)-1) >> 1)), 10, label);
            }
        y = text_line_height() * 2 + 10;
        rom_osRecvMesg(0x801461D0u, 0, 1);
        text_font_set(11);
        rom_osSendMesg(0x801461D0u, 0, 0);
        visible = 0;
        for (index = 0; index < 14; index++)
            {
                if (!pp_ld_s32(0x80116D14u + (u32)index * 4u) || index < LD(options_menu.scroll) || visible >= LD(options_menu.visible_rows))
                    {
                        continue;
                    }
                switch (index)
                    {
                        case 1:
                            options_row_draw(1, 160, y, pp_ld_u32(LD(g_lang_strs) + 13 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(LD(g_options.player_arrows) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 2:
                            options_row_draw(2, 160, y, pp_ld_u32(LD(g_lang_strs) + 15 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(LD(g_opt) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 3:
                            options_row_draw(3, 160, y, pp_ld_u32(LD(g_lang_strs) + 16 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(LD(g_options.radar_on) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 4:
                            options_row_draw(4, 160, y, pp_ld_u32(LD(g_lang_strs) + 17 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(pp_ld_s8(0x80146108u + 2 * 1u) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 5:
                            options_row_draw(5, 160, y, pp_ld_u32(LD(g_lang_strs) + 18 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(LD(g_options.countdown_clock_on) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 6:
                            options_row_draw(6, 160, y, pp_ld_u32(LD(g_lang_strs) + 19 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(LD(g_options.tach_on) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 7:
                            options_row_draw(7, 160, y, pp_ld_u32(LD(g_lang_strs) + 20 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(pp_ld_s8(0x80146108u + 5 * 1u) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 8:
                            options_row_draw(8, 160, y, pp_ld_u32(LD(g_lang_strs) + 21 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(LD(g_options.odometer_on) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 9:
                            options_row_draw(9, 160, y, pp_ld_u32(LD(g_lang_strs) + 22 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(LD(g_options.counters_on) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 10:
                            options_row_draw(10, 160, y, pp_ld_u32(LD(g_lang_strs) + 23 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(LD(g_options.shifter_on) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 11:
                            options_row_draw(11, 160, y, pp_ld_u32(LD(g_lang_strs) + 24 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(pp_ld_s8(0x80146108u + 9 * 1u) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 12:
                            options_row_draw(12, 160, y, pp_ld_u32(LD(g_lang_strs) + 26 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(LD(g_options.wrong_way_on) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 13:
                            options_row_draw(13, 160, y, pp_ld_u32(LD(g_lang_strs) + 14 * 4u), pp_ld_u32(LD(menu_assets.strings) + (u32)(LD(g_options.coin_display) + pp_ld_u16(LD(menu_assets.header) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 0:
                            options_row_draw(0, 160, y, pp_ld_u32(LD(g_lang_strs) + 25 * 4u), pp_ld_u32(0x801164D0u + (u32)LD(g_language.current) * 4u));
                        break;
                    }
                y = y + text_line_height();
                visible++;
            }
        screen_fade_set(-1.0f);
        text_shadow_set(LD(g_text.menu_shadow_a), LD(g_text.menu_shadow_b));
        text_depth_set(-1.0f);
        return 1;
    }
}

PPRet pp_thunk_options_screen_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_options_screen_draw(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_options_screen_draw = { "options_screen_draw", 0x8010AEACu, "i", 'i', 32, pp_thunk_options_screen_draw, 'g' };
