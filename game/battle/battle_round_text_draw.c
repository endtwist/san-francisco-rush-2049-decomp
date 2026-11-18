/*
 * battle_round_text_draw — battle-mode HUD task that draws the round or score line.
 *
 * The HUD task handler (descriptor at 0x801172C4; the argument is the task record). A
 * pending pad-config flag (+0x1A) is consumed first with Input_ApplyPadConfig and, if it
 * is still set, the frame is skipped. Otherwise, holding the 0x801461D0 queue lock with
 * slot 13, it formats the line into a stack buffer (fcvt_wrapper with format 0x801210CC or
 * 0x801210E0, a fixed string-table entry for states 7 and 8, empty for state 6), picks its
 * colour with dispatch_handler and draws it centred on the anchor at 0x80117280
 * (object_manager_update is the text width). Returns 1.
 *
 * ROM: 0x8010B5D0 (556 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_battle_round_text_draw(u32 rec)
{
    PP_FRAME(fp, 0x98);
    if (pp_ld_s8(rec + 0x1A) != 0) {
        pp_st_s8(rec + 0x1A, 0);
        UpdateBlit(rec);
        if (pp_ld_s8(rec + 0x1A) != 0)
            return 1;
    }
    text_depth_set(0.0f);
    rom_osRecvMesg(0x801461D0u, 0, 1);
    pp_st_u32(fp + 0x44, text_font_set(13));
    rom_osSendMesg(0x801461D0u, 0, 0);
    s32 x = LD(pause_panel.anchor_x), y = LD(pause_panel.anchor_y);
    u32 buf = fp + 0x60, str = buf;
    pp_st_u32(fp + 0x88, buf);
    pp_st_u32(fp + 0x90, (u32)x);
    pp_st_u32(fp + 0x8C, (u32)y);
    if (pp_ld_s8(0x80117350u) != 0) {
        pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf), pp_ai(0x801210CCu),
                  pp_ai(LD(p1_cur, 5, buttons) + 1), pp_ai(pp_ld_u32(LD(g_lang_strs) + 0x3A4)));
        text_color_set(1);
    } else {
        s32 st = LD(walk_disable);
        if (st == 7 || st == 8) {
            u32 idx = pp_ld_u16(LD(menu_assets.header) + 0x70);
            str = pp_ld_u32(LD(menu_assets.strings) + idx * 4u + (u32)st * 4u);
            pp_st_u32(fp + 0x88, str);
            text_color_set(1);
        } else if (st == 6) {
            pp_st_u8(buf, 0);
        } else {
            u32 t = LD(p1_cur, 5, buttons);
            u32 rp = LD(players, t, handle);
            u32 idx = pp_ld_u16(LD(menu_assets.header) + 0x70);
            pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf), pp_ai(0x801210E0u),
                      pp_ai(pp_ld_u32(rp) + 0x14), pp_ai(pp_ld_u32(LD(menu_assets.strings) + idx * 4u)));
            text_color_set(pp_ld_u32(0x801146ACu + pp_ld_u32(0x8015698Cu) * 4u));
        }
    }
    u32 w = text_width(str, -1);
    text_draw((s32)(s16)((u32)x - (w >> 1)), y, str);
    text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_battle_round_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_battle_round_text_draw(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_battle_round_text_draw = { "battle_round_text_draw", 0x8010B5D0u, "i", 'i', 32, pp_thunk_battle_round_text_draw, 'o' };
