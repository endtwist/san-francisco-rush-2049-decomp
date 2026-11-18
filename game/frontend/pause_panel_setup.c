/*
 * pause_panel_setup — builds the pause or attract panel for a kind.
 *
 * Stores kind in 0x801170FC and calls pause_panel_clear, then for kind 1, 6 and 7 or 8 lays out the panel boxes (ui_box_create, sized from the text widths and line heights) and starts the panel sounds
 * (NewMultiBlit).
 *
 * ROM: 0x800B4FB0 (1472 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

#define W2_G 0x8017A4E0u

static void w2_lock(s32 arg)
{
    rom_osRecvMesg(0x801461D0u, 0, 1);
    text_font_set(arg);     /* IPA: $s2 */
    rom_osSendMesg(0x801461D0u, 0, 0);
}

static s32 w2_sum(void) { return text_line_height(); }

static s32 w2_width(u32 str)
{
    return text_width(str, -1);
}

static void w2_box(s32 x0, s32 y0, s32 x1, s32 y1, u32 cb)
{
    ui_box_create(x0, y0, x1, y1, 0xB0u, cb, 0, 0);
}

static u32 w2_sound(u32 desc)
{
    return NewMultiBlit(0, 0, desc, 1);
}

static u32 w2_str(u32 off) { return pp_ld_u32(pp_ld_u32(W2_G + 4) + off); }

void pp_pause_panel_setup(s32 kind);

/* pause_panel_setup @ 0x800B4FB0: hand decompiled (wave2/loop) */
void pp_pause_panel_setup(s32 kind)
{
    ST(walk_disable, kind);
    pause_panel_clear();
    s32 v = LD(walk_disable);
    if (v == 1) {
        if (LD(pause_panel.blit_kind_1) == 0) ST(pause_panel.blit_kind_1, w2_sound(0x80117284u));
        pause_msg_box_update();
        w2_lock(0xD);
        s32 cx = LD(pause_panel.anchor_x);
        s32 h = w2_sum();
        s32 y = h * 2 + LD(pause_panel.anchor_y);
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
        ST(pause_panel.blit_shared, w2_sound(0x801172A8u));
        ST(pause_panel.blit_kind_6, w2_sound(0x801172CCu));
    } else if (v == 6) {
        pp_st_u8(0x80117354u, 0);
        pause_msg_box_update();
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
        s32 n = LD(g_num_humans);
        if (n > 0) {
            half = wa / 2;
            u32 off = 0;
            for (s32 i = 0; i < n; i++, off += 0x18) {
                s32 px = pp_ld_s32(0x80117100u + (u32)(n * 96) + off - 0x50);
                s32 h1 = w2_sum();
                s32 py = pp_ld_s32(0x80117100u + (u32)(LD(g_num_humans) * 96) + off - 0x4C) - h1;
                s32 h2 = w2_sum();
                w2_box(px - half - 8, py - 4, half + px + 8, h2 * 2 + py + 4, 0);
                n = LD(g_num_humans);
            }
        }
        ST(pause_panel.blit_shared, w2_sound(0x801172A8u));
        ST(pause_panel.blit_kind_7, w2_sound(0x80117314u));
    } else if (v == 7 || v == 8) {
        pp_st_u8(0x80117354u, 0);
        pause_msg_box_update();
        w2_lock(0xD);
        s32 cx = LD(pause_panel.anchor_x);
        s32 h = w2_sum();
        s32 y = h * 2 + LD(pause_panel.anchor_y);
        w2_lock(0xA);
        s32 w = w2_width(w2_str(0x360));
        s32 lh = w2_sum();
        s32 half = w / 2;
        w2_box(cx - half - 8, y - 4, half + cx + 8, lh * 2 + y + 4, 0);
        ST(pause_panel.blit_shared, w2_sound(0x801172A8u));
        ST(pause_panel.blit_kind_8, w2_sound(0x801172F0u));
    }
}

PPRet pp_thunk_pause_panel_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pause_panel_setup((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pause_panel_setup = { "pause_panel_setup", 0x800B4FB0u, "i", 'v', 32, pp_thunk_pause_panel_setup, 'o' };
