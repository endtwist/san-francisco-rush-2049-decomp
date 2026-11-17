/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : options_hud_list_draw
 *   ROM addr : 0x8010A8D0   size: 1500 bytes   image: game
 *   source   : tools/port2/ui/wrap/options_hud_list_draw.c : options_hud_list_draw (attempt, slice)
 *   oracle   : PASS 4/4 differentials on game/tests/oracle_ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/frontend/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_options_hud_list_draw(void);

/* options_hud_list_draw @ 0x8010A8D0: mechanically ported by port.py */
void pp_options_hud_list_draw(void)
{
    PP_FRAME(_fp, 8);
    {
        s32 index;
        s32 x;
        s32 y;
        u32 row;
        u32 label;
        pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
        pp_st_s32(0x80118E24u, 1);
        pp_st_s32(0x80118E20u, 0);
        pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(3.232e4f));
        pp_call_v(0x800A6244u, "iiiii", "title_pos_calc", 5, pp_ai(0), pp_ai(0x80116CFCu), pp_ai(0x80150B70u), pp_ai(0), pp_ai(_fp + 0));
        x = pp_ld_s16(_fp + 0 + 0 * 2u);
        y = pp_ld_s16(_fp + 0 + 1 * 2u);
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(13));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
        label = pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 50 * 4u);
        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s16)((u32)x - (pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(label), pp_ai((u32)(s16)-1)) >> 1))), pp_ai((u32)(s16)y), pp_ai(label));
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(11));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        for (index = 0; index < 14; index++)
            {
                row = 0x8011650Cu + (u32)index * 64u;
                if ((pp_ld_f32(row + 8 /*OptionRow.angle*/) > 0.6981317f && pp_ld_f32(row + 8 /*OptionRow.angle*/) < 2.443461f) || pp_ld_u8(row + 60 /*OptionRow.alpha*/) == 0)
                    {
                        continue;
                    }
                pp_call_v(0x800ED66Cu, "f", "screen_fade_set", 1, pp_af((f32)pp_ld_u8(row + 60 /*OptionRow.alpha*/)));
                pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(32384.0f));
                pp_call_v(0x800A6244u, "iiiii", "title_pos_calc", 5, pp_ai(0), pp_ai(row + 48 /*OptionRow.position*/), pp_ai(0x80150B70u), pp_ai(0), pp_ai(_fp + 0));
                x = pp_ld_s16(_fp + 0 + 0 * 2u) + 50;
                y = pp_ld_s16(_fp + 0 + 1 * 2u);
                switch (index)
                    {
                        case 1:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(1), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 13 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 10 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 2:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(2), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 15 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 0 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 3:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(3), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 16 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 1 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 4:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(4), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 17 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 2 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 5:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(5), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 18 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 3 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 6:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(6), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 19 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 4 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 7:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(7), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 20 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 5 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 8:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(8), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 21 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 6 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 9:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(9), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 22 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 7 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 10:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(10), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 23 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 8 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 11:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(11), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 24 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 9 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 12:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(12), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 26 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 18 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 13:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(13), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 14 * 4u)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*MenuAssets.values*/) + (u32)(pp_ld_s8(0x80146108u + 11 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*MenuAssets.header*/) + 32 /*ResourceHeader.string_offset*/)) * 4u)));
                        break;
                        case 0:
                            pp_call_v(0x8010A7A4u, "iiiii", "options_row_draw", 5, pp_ai(0), pp_ai((u32)x), pp_ai((u32)y), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*MenuAssets.labels*/) + 25 * 4u)), pp_ai(pp_ld_u32(0x801164D0u + (u32)pp_ld_s16(0x8013FEC8u) * 4u)));
                        break;
                    }
            }
        pp_call_v(0x800B82C8u, "", "particle_velocity_set", 0);
        pp_st_s32(0x80118E24u, 3);
        pp_st_s32(0x80118E20u, 0);
        pp_call_v(0x800ED66Cu, "f", "screen_fade_set", 1, pp_af(-1.0f));
        pp_call_v(0x800BEA3Cu, "ii", "text_shadow_set", 2, pp_ai(pp_ld_u32(0x801146BCu + 0 /*Color4.rgba*/)), pp_ai(pp_ld_u32(0x801146C0u + 0 /*Color4.rgba*/)));
        pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    }
}

PPRet pp_thunk_options_hud_list_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_hud_list_draw();
    return r;
}
const PPPortInfo pp_info_options_hud_list_draw = { "options_hud_list_draw", 0x8010A8D0u, "", 'v', 32, pp_thunk_options_hud_list_draw, 'g' };
