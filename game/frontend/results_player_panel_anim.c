/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : results_player_panel_anim   ROM addr 0x80100564   size 1576 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              results_player_panel_anim); no C existed anywhere.
 *   what     : results-screen blit callback (template table 0x80113614..): per player
 *              i < 0x80151AD0: state 0x80154618[i]==1 -> game_results_exit(i) (player
 *              index in the callee's arg slot sp+0); otherwise, unless the player record
 *              (0x8014A118 + i*0x4C) has b1 == 5, draws the place/name line in the
 *              player's panel (layout table 0x80113EE0 + n*96 + i*24), then either the
 *              "press start" prompt (camera_auto_follow box) or the results menu: rows
 *              j = scroll(0x8014A100[i])..11 (row 8 skipped, at most 0x8014A10A rows),
 *              the selected row 0x8014A0F8[i] in colour 0x16, row 10 with its value.
 *              The blit argument is spilled, never read. Returns 1.
 *   IPA      : slot_state_setup (0x800B4200) takes its argument in $s2;
 *              game_results_exit (0x800FFDE8) reads its player at entry sp+0.
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

static void w2_text(s32 x, s32 y, u32 s)
{
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)y), pp_ai(s));
}
static void w2_colour(s32 c) { pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai((u32)c)); }
static u32 w2_width(u32 s) { return pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(s), pp_ai((u32)-1)); }
static u32 w2_layout(s32 i) { return 0x80113EE0u + (u32)(pp_ld_s16(0x80151AD0u) * 96) + (u32)(i * 24); }
static u32 w2_str(u32 idx_off, s32 k)
{
    return pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu) + idx_off) * 4 + (u32)(k * 4));
}

s32 pp_results_player_panel_anim(u32 blt);

/* results_player_panel_anim @ 0x80100564: hand decompiled (wave2/loop) */
s32 pp_results_player_panel_anim(u32 blt)
{
    PP_FRAME(_fp, 0x168);
    (void)blt;
    const u32 txt = _fp + 0x114, tmp = _fp + 0x104;
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    for (s32 i = 0; i < pp_ld_s16(0x80151AD0u); i++) {
        if (pp_ld_u32(0x80154618u + (u32)i * 4) == 1) {
            pp_call_v(0x800FFDE8u, "i", "game_results_exit", 1, pp_ai((u32)i));   /* IPA: sp+0 */
            continue;
        }
        u32 rec = 0x8014A118u + (u32)i * 0x4C;
        pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(0xB));     /* IPA: $s2 */
        pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        if (pp_ld_u8(rec + 1) == 5) continue;
        u32 joined = 0x8015418Cu + (u32)i;
        if (pp_ld_s8(joined) != 1 && !(pp_ld_u32(0x801174B4u) & 0x7C0000u)) continue;
        u32 lay = w2_layout(i);
        s32 y = pp_ld_s32(lay - 0x5C), x = pp_ld_s32(lay - 0x50);
        w2_colour((s32)pp_ld_u32(0x801146ACu + (u32)i * 4));
        y += 10;
        if (pp_ld_s8(0x80156CF0u + (u32)i * 16) == 0) {
            pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(txt), pp_ai(0x80120240u), pp_ai((u32)(i + 1)),
                      pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x3A4)));
        } else {
            pp_call_v(0x800BE7BCu, "iii", "race_position_update", 3, pp_ai(tmp), pp_ai(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 0x14), pp_ai(0x45));
            pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(txt), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x94)), pp_ai(tmp));
        }
        u32 w = w2_width(txt);
        w2_text(x - (s32)(w >> 1), y, txt);
        pp_call_i(0x800B3F50u, "", "text_line_height", 0);
        if (pp_ld_s8(joined) == 0) {
            if (!(pp_ld_u32(0x801174B4u) & 0x7C0000u)) continue;
            w2_colour(1);
            pp_st_u32(0x80118E24u, 1);
            pp_st_u32(0x80118E20u, 1);
            lay = w2_layout(i);
            s32 bw = pp_ld_s32(lay - 0x58);
            pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7,
                      pp_ai((u32)(s32)pp_ld_s16(lay - 0x4E)), pp_ai((u32)(s32)pp_ld_s16(lay - 0x4A)),
                      pp_ai((u32)(s32)(s16)(bw / 2)), pp_ai((u32)(s32)pp_ld_s16(lay - 0x52)),
                      pp_ai((u32)-1), pp_ai(0), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x98)));
            pp_st_u32(0x80118E24u, 3);
            pp_st_u32(0x80118E20u, 0);
            continue;
        }
        lay = w2_layout(i);
        s32 rx = pp_ld_s32(lay - 0x50) + 10, ry = pp_ld_s32(lay - 0x5C) + 0x18;
        s32 drawn = 0;
        for (s32 j = 0; j != 12; j++) {
            if (j < pp_ld_s16(0x8014A100u + (u32)i * 2)) continue;
            if (j == 8) continue;
            s32 st = pp_ld_s8(0x80144036u + (u32)pp_ld_u8(rec + 1) * 772);
            if (st == 0 && j == 10) w2_colour(3);
            else w2_colour(j == pp_ld_s16(0x8014A0F8u + (u32)i * 2) ? 0x16 : 1);
            u32 s = w2_str(0x26, j);
            s32 ty;
            if (j == 11) {
                s32 cx = pp_ld_s16(w2_layout(i) - 0x4E);
                w = w2_width(s);
                ty = (s16)ry;
                w2_text(cx - (s32)(w >> 1), ty, s);
            } else {
                s32 lx = (s16)rx;
                w = w2_width(s);
                ty = (s16)ry;
                w2_text(lx - (s32)w, ty, s);
            }
            if (j == 10) {
                st = pp_ld_s8(0x80144036u + (u32)pp_ld_u8(rec + 1) * 772);
                if (st == 0) s = w2_str(0x20, 0);
                else s = w2_str(0x22, pp_ld_s8(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 0x2B));
                w2_text((s16)(rx + 0x14), ty, s);
            }
            drawn++;
            ry += 16;
            if (!(drawn < pp_ld_s16(0x8014A10Au))) break;
        }
    }
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_results_player_panel_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_results_player_panel_anim(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_results_player_panel_anim = { "results_player_panel_anim", 0x80100564u, "i", 'i', 32, pp_thunk_results_player_panel_anim, 'o' };
