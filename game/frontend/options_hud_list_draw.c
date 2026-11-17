/*
 * options_hud_list_draw — draws the list of HUD options.
 *
 * Projects the list anchor (0x80116CFC) with title_pos_calc and draws one row per HUD option (PLAYER ARROWS, LAP TIMES, TRACK MAP, RADAR and so on) with its value, using depth 0 and justify (0, 1).
 *
 * ROM: 0x8010A8D0 (1500 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_options_hud_list_draw(void);

void pp_options_hud_list_draw(void)
{
    PP_FRAME(_fp, 8);
    {
        s32 index;
        s32 x;
        s32 y;
        u32 row;
        u32 label;
        text_depth_set(0.0f);
        pp_st_s32(0x80118E24u, 1);
        pp_st_s32(0x80118E20u, 0);
        text_depth_set(3.232e4f);
        title_pos_calc(0, 0x80116CFCu, 0x80150B70u, 0, _fp + 0);
        x = pp_ld_s16(_fp + 0 + 0 * 2u);
        y = pp_ld_s16(_fp + 0 + 1 * 2u);
        rom_osRecvMesg(0x801461D0u, 0, 1);
        text_font_set(13);
        rom_osSendMesg(0x801461D0u, 0, 0);
        text_color_set(1);
        label = pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 50 * 4u);
        text_draw((s16)((u32)x - ((u32)text_width(label, (s16)-1) >> 1)), (s16)y, label);
        rom_osRecvMesg(0x801461D0u, 0, 1);
        text_font_set(11);
        rom_osSendMesg(0x801461D0u, 0, 0);
        for (index = 0; index < 14; index++)
            {
                row = 0x8011650Cu + (u32)index * 64u;
                if ((pp_ld_f32(row + 8 /*OptionRow.angle*/) > 0.6981317f && pp_ld_f32(row + 8 /*OptionRow.angle*/) < 2.443461f) || pp_ld_u8(row + 60 /*OptionRow.alpha*/) == 0)
                    {
                        continue;
                    }
                screen_fade_set((f32)pp_ld_u8(row + 60 /*OptionRow.alpha*/));
                text_depth_set(32384.0f);
                title_pos_calc(0, row + 48 /*OptionRow.position*/, 0x80150B70u, 0, _fp + 0);
                x = pp_ld_s16(_fp + 0 + 0 * 2u) + 50;
                y = pp_ld_s16(_fp + 0 + 1 * 2u);
                switch (index)
                    {
                        case 1:
                            options_row_draw(1, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 13 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 10 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 2:
                            options_row_draw(2, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 15 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 0 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 3:
                            options_row_draw(3, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 16 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 1 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 4:
                            options_row_draw(4, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 17 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 2 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 5:
                            options_row_draw(5, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 18 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 3 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 6:
                            options_row_draw(6, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 19 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 4 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 7:
                            options_row_draw(7, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 20 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 5 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 8:
                            options_row_draw(8, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 21 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 6 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 9:
                            options_row_draw(9, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 22 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 7 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 10:
                            options_row_draw(10, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 23 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 8 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 11:
                            options_row_draw(11, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 24 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 9 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 12:
                            options_row_draw(12, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 26 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 18 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 13:
                            options_row_draw(13, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 14 * 4u), pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 11 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u));
                        break;
                        case 0:
                            options_row_draw(0, x, y, pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 25 * 4u), pp_ld_u32(0x801164D0u + (u32)pp_ld_s16(0x8013FEC8u) * 4u));
                        break;
                    }
            }
        view_records_reset_all();
        pp_st_s32(0x80118E24u, 3);
        pp_st_s32(0x80118E20u, 0);
        screen_fade_set(-1.0f);
        text_shadow_set(pp_ld_u32(0x801146BCu + 0 /*Color4.rgba*/), pp_ld_u32(0x801146C0u + 0 /*Color4.rgba*/));
        text_depth_set(-1.0f);
    }
}

PPRet pp_thunk_options_hud_list_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_hud_list_draw();
    return r;
}
const PPPortInfo pp_info_options_hud_list_draw = { "options_hud_list_draw", 0x8010A8D0u, "", 'v', 32, pp_thunk_options_hud_list_draw, 'g' };
