/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : pause_panel_setup   ROM addr 0x800B4FB0   size 1472 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              pause_panel_setup); no C existed anywhere.
 *   what     : pause/attract panel setup: stores its argument (panel kind) in
 *              0x801170FC, calls pause_panel_clear, then for kind 1 / 6 / 7-8 lays out
 *              the panel boxes (ambient_sound_set = box draw call, sized from
 *              object_manager_update text widths and object_bytes_sum_global line
 *              heights) and starts the panel sounds (sound_control).
 *   IPA      : slot_state_setup (0x800B4200) takes its argument in $s2.
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

#define W2_G 0x8017A4E0u

static void w2_lock(s32 arg)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)arg));     /* IPA: $s2 */
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
}

static s32 w2_sum(void) { return (s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0); }

static s32 w2_width(u32 str)
{
    return (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(str), pp_ai((u32)-1));
}

static void w2_box(s32 x0, s32 y0, s32 x1, s32 y1, u32 cb)
{
    pp_call_i(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, pp_ai((u32)x0), pp_ai((u32)y0), pp_ai((u32)x1),
              pp_ai((u32)y1), pp_ai(0xB0u), pp_ai(cb), pp_ai(0), pp_ai(0));
}

static u32 w2_sound(u32 desc)
{
    return pp_call_i(0x800B37E8u, "iiii", "NewMultiBlit", 4, pp_ai(0), pp_ai(0), pp_ai(desc), pp_ai(1));
}

static u32 w2_str(u32 off) { return pp_ld_u32(pp_ld_u32(W2_G + 4) + off); }

void pp_pause_panel_setup(s32 kind);

/* pause_panel_setup @ 0x800B4FB0: hand decompiled (wave2/loop) */
void pp_pause_panel_setup(s32 kind)
{
    pp_st_s32(0x801170FCu, kind);
    pp_call_v(0x800B4E68u, "", "pause_panel_clear", 0);
    s32 v = pp_ld_s32(0x801170FCu);
    if (v == 1) {
        if (pp_ld_u32(0x80117338u) == 0) pp_st_u32(0x80117338u, w2_sound(0x80117284u));
        pp_call_v(0x800B438Cu, "", "pause_msg_box_update", 0);
        w2_lock(0xD);
        s32 cx = pp_ld_s16(0x80117280u);
        s32 h = w2_sum();
        s32 y = h * 2 + pp_ld_s16(0x80117282u);
        w2_lock(0xA);
        s32 wmax = 0;
        for (u32 off = 0; off != 0x20; off += 4) {
            u32 tab = pp_ld_u32(W2_G + 0x10) + pp_ld_u16(pp_ld_u32(W2_G + 0xC) + 0x70) * 4u;
            s32 w = w2_width(pp_ld_u32(tab + off + 4));
            if (wmax < w) wmax = w;
        }
        s32 lh = w2_sum();
        s32 half = wmax / 2;
        w2_box(cx - half - 8, y - 4, half + cx + 8, lh * 8 + y + 4, 0);
        pp_st_u32(0x8011733Cu, w2_sound(0x801172A8u));
        pp_st_u32(0x80117340u, w2_sound(0x801172CCu));
    } else if (v == 6) {
        pp_st_u8(0x80117354u, 0);
        pp_call_v(0x800B438Cu, "", "pause_msg_box_update", 0);
        w2_lock(0xA);
        s32 cx = pp_ld_s32(0x80117128u);
        s32 h = w2_sum();
        s32 y = pp_ld_s32(0x8011712Cu) - h / 2;
        s32 w = w2_width(w2_str(0x388));
        s32 lh = w2_sum();
        s32 half = w / 2;
        w2_box(cx - half - 8, y - 4, half + cx + 8, lh + y + 4, 0x80094FE8u);
        w2_lock(0xB);
        s32 wa = w2_width(w2_str(0x2AC));
        s32 wb = w2_width(w2_str(0x2A8));
        if (!((u32)wb < (u32)wa)) wa = w2_width(w2_str(0x2A8));
        s32 n = pp_ld_s16(0x8014A108u);
        if (n > 0) {
            half = wa / 2;
            u32 off = 0;
            for (s32 i = 0; i < n; i++, off += 0x18) {
                s32 px = pp_ld_s32(0x80117100u + (u32)(n * 96) + off - 0x50);
                s32 h1 = w2_sum();
                s32 py = pp_ld_s32(0x80117100u + (u32)(pp_ld_s16(0x8014A108u) * 96) + off - 0x4C) - h1;
                s32 h2 = w2_sum();
                w2_box(px - half - 8, py - 4, half + px + 8, h2 * 2 + py + 4, 0);
                n = pp_ld_s16(0x8014A108u);
            }
        }
        pp_st_u32(0x8011733Cu, w2_sound(0x801172A8u));
        pp_st_u32(0x80117348u, w2_sound(0x80117314u));
    } else if (v == 7 || v == 8) {
        pp_st_u8(0x80117354u, 0);
        pp_call_v(0x800B438Cu, "", "pause_msg_box_update", 0);
        w2_lock(0xD);
        s32 cx = pp_ld_s16(0x80117280u);
        s32 h = w2_sum();
        s32 y = h * 2 + pp_ld_s16(0x80117282u);
        w2_lock(0xA);
        s32 w = w2_width(w2_str(0x360));
        s32 lh = w2_sum();
        s32 half = w / 2;
        w2_box(cx - half - 8, y - 4, half + cx + 8, lh * 2 + y + 4, 0);
        pp_st_u32(0x8011733Cu, w2_sound(0x801172A8u));
        pp_st_u32(0x80117344u, w2_sound(0x801172F0u));
    }
}

PPRet pp_thunk_pause_panel_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pause_panel_setup((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pause_panel_setup = { "pause_panel_setup", 0x800B4FB0u, "i", 'v', 32, pp_thunk_pause_panel_setup, 'o' };
