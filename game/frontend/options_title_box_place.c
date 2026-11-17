/*
 * options_title_box_place — places the title box of the options page.
 *
 * Selects font 13 under the text lock, builds the title text (the "CONTROLLER %d" string, with the current player's number, when 0x80116DA8 is set; otherwise string +0xC8) and measures it. It then moves the existing box
 * (0x80116DA4) with ui_box_move, or creates it with ui_box_create, centred at x 152 and y 6 and as wide as the text plus margins.
 *
 * ROM: 0x800DA174 (332 bytes)
 */
#include "pp_rt.h"

void pp_options_title_box_place(void)
{
    PP_FRAME(fp, 0x48);                   /* char buf[] at ROM sp+0x44 */
    u32 buf = fp, w, v;
    pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_v(0x800B4200u, "i", "text_font_set", 1, pp_ai(13));
    pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    if (pp_ld_s8(0x80116DA8u) != 0) {
        pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf), pp_ai(0x80121004u),
                  pp_ai(pp_ld_u32(0x8015698Cu) + 1), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x3A4)));
        w = pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(buf), pp_ai((u32)-1));
    } else {
        w = pp_call_i(0x800B3FA4u, "ii", "text_width", 2,
                      pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0xC8)), pp_ai((u32)-1));
    }
    s32 half = (s32)w / 2;
    if (pp_ld_u32(0x80116DA4u) != 0) {
        v = pp_call_i(0x800B3F50u, "", "text_line_height", 0);
        pp_call_v(0x800B39BCu, "iiiii", "ui_box_move", 5, pp_ai(pp_ld_u32(0x80116DA4u)),
                  pp_ai((u32)(0x98 - half)), pp_ai(6), pp_ai((u32)(half + 0xA8)), pp_ai(v + 14));
    } else {
        v = pp_call_i(0x800B3F50u, "", "text_line_height", 0);
        v = pp_call_i(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, pp_ai((u32)(0x98 - half)), pp_ai(6),
                      pp_ai((u32)(half + 0xA8)), pp_ai(v + 14), pp_ai(0xB0), pp_ai(0), pp_ai(0), pp_ai(0));
        pp_st_u32(0x80116DA4u, v);
    }
}

PPRet pp_thunk_options_title_box_place(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_title_box_place();
    return r;
}
const PPPortInfo pp_info_options_title_box_place = { "options_title_box_place", 0x800DA174u, "", 'v', 32, pp_thunk_options_title_box_place, 'o' };
