/*
 * results_menu_draw — draws the results screen of the current game mode.
 *
 * Selects depth 0 and justify (1, 3), draws the title (text table 0x8017A4E4 +0xFC) with font 13 and then the enabled menu rows (results_menu_row_enabled) with font 10, and calls the per-mode table: stunt
 * (results_standings_stunt_draw) or battle (results_standings_battle_draw).
 *
 * ROM: 0x8010221C (548 bytes)
 */
#include "pp_rt.h"

void pp_results_menu_draw(void)
{
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 1);
    pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(13));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
    s32 x = pp_ld_u8(0x80114724u);
    s32 y = pp_ld_u8(0x80114725u);
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)y),
              pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0xFC)));
    y = 0x76;
    pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(10));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    for (s32 i = 0; i != 7; i++) {
        if (pp_call_i(0x800F84B0u, "i", "results_menu_row_enabled", 1, pp_ai((u32)i)) == 0)
            continue;
        u32 str = pp_ld_u32(pp_ld_u32(0x8017A4F0u) + pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x5A) * 4u + (u32)i * 4u);
        if (i == 0) {
            s32 m = pp_ld_s32(0x8014A110u);
            if (m != 4 && m != 6)
                str = pp_ld_u32(pp_ld_u32(0x8017A4E4u));
        }
        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(i == pp_ld_s32(0x801391E0u) ? 0x16 : 1));
        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)y), pp_ai(str));
        y = (s16)(y + (s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0));
    }
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    switch (pp_ld_u32(0x8014A110u)) {
    case 0: case 2: case 3: case 5:
        pp_call_v(0x80100E58u, "", "func_80100E58", 0);
        break;
    case 4:
        pp_call_v(0x80101D84u, "", "results_standings_stunt_draw", 0);
        break;
    case 6:
        pp_call_v(0x80101904u, "", "results_standings_battle_draw", 0);
        break;
    default:
        break;
    }
}

PPRet pp_thunk_results_menu_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_menu_draw();
    return r;
}
const PPPortInfo pp_info_results_menu_draw = { "results_menu_draw", 0x8010221Cu, "", 'v', 32, pp_thunk_results_menu_draw, 'o' };
