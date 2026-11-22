/*
 * pause_panel_setup — builds the pause or attract panel for a kind.
 *
 * Stores kind in 0x801170FC and calls pause_panel_clear, then for kind 1, 6 and 7 or 8 lays out the panel boxes (ui_box_create, sized from the text widths and line heights) and starts the panel sounds
 * (NewMultiBlit).
 *
 * ROM: 0x800B4FB0 (1472 bytes)
 * Native: the kind is walk_disable, the panel anchor and the blit handles are pause_panel, the player anchors are pause_pos[(humans - 1) * 4 + player] (x, y), the strings are entries
 * of the language table (native/nat_str.h) and of the menu-asset table (lang_text.strings with the header halfword +0x70); the blit descriptors handed to NewMultiBlit are the
 * records of unk_80117284 (the last word of the member before each is the descriptor's address); the box callback of kind 6 is the ROM code address of
 * blit_controllers_present_update, passed as the address until ui_box_create is converted.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "rom_calls.h"
void pp_pause_panel_clear(void);
arr_80116DE4_t * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
s32 pp_text_width(const u8 *str, s16 maxlen);

s32 pp_text_font_set(s32 selection);
s16 pp_text_line_height(void);

#undef pause_panel_setup /* rom_calls.h: the registry call macro of this function */

Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);
void msg_box_draw(void);    /* frontend/fe10_ptend.c: the pause message box */

void pp_pause_panel_setup(s32 kind);

#define LOCK nat_map_n64(&arr_801461C0[4])   /* the text display lock */

static void font_lock(s32 arg)
{
    rom_osRecvMesg(LOCK, 0, 1);
    pp_text_font_set(arg);
    rom_osSendMesg(LOCK, 0, 0);
}

static s32 str_width(const u8 *str)
{
    return pp_text_width(str, -1);
}

static void panel_box(s32 x0, s32 y0, s32 x1, s32 y1, u32 cb)
{
    pp_ui_box_create(x0, y0, x1, y1, 0xB0u, cb, 0, 0);
}

/* the blit of descriptor `index` of the pause panel's table */
static Blit *sound(s32 index)
{
    return pp_NewMultiBlit(0, 0, &NAT_AT(pause_blits, index), 1);
}

static const u8 *lang_str(u32 off)
{
    return nat_str_entry(lang_text.strs, off);
}

void pp_pause_panel_setup(s32 kind)
{
    s32 v;

    walk_disable = kind;
    pp_pause_panel_clear();
    v = walk_disable;
    if (v == 1) {
        s32 cx, h, y, wmax, lh, half;
        u32 off;

        if (pause_panel.blit_kind_1 == NULL) pause_panel.blit_kind_1 = sound(0);
        msg_box_draw();
        font_lock(0xD);
        cx = pause_panel.anchor_x;
        h = pp_text_line_height();
        y = h * 2 + pause_panel.anchor_y;
        font_lock(0xA);
        wmax = 0;
        for (off = 0; off != 0x20; off += 4) {
            u32 tab = (u32)nat_be16(lang_text.header, 0x70) * 4u;
            s32 w = str_width(nat_str_entry(lang_text.strings, tab + off + 4));

            if (wmax < w) wmax = w;
        }
        lh = pp_text_line_height();
        half = wmax / 2;
        panel_box(cx - half - 8, y - 4, half + cx + 8, lh * 8 + y + 4, 0);
        pause_panel.blit_shared = sound(1);
        pause_panel.blit_kind_6 = sound(2);
    } else if (v == 6) {
        s32 cx, h, y, w, lh, half, wa, wb, n;

        pause_menu_flip = 0;
        msg_box_draw();
        font_lock(0xA);
        cx = pause_pos[1].x;
        h = pp_text_line_height();
        y = pause_pos[1].y - h / 2;
        w = str_width(lang_str(0x388));
        lh = pp_text_line_height();
        half = w / 2;
        panel_box(cx - half - 8, y - 4, half + cx + 8, lh + y + 4, 0x80094FE8u);
        font_lock(0xB);
        wa = str_width(lang_str(0x2AC));
        wb = str_width(lang_str(0x2A8));
        if (!((u32)wb < (u32)wa)) wa = str_width(lang_str(0x2A8));
        n = num_humans;
        if (n > 0) {
            s32 i;

            half = wa / 2;
            for (i = 0; i < n; i++) {
                s32 px = NAT_AT(pause_pos, (n - 1) * 4 + i).x;
                s32 h1 = pp_text_line_height();
                s32 py = NAT_AT(pause_pos, (num_humans - 1) * 4 + i).y - h1;
                s32 h2 = pp_text_line_height();

                panel_box(px - half - 8, py - 4, half + px + 8, h2 * 2 + py + 4, 0);
                n = num_humans;
            }
        }
        pause_panel.blit_shared = sound(1);
        pause_panel.blit_kind_7 = sound(4);
    } else if (v == 7 || v == 8) {
        s32 cx, h, y, w, lh, half;

        pause_menu_flip = 0;
        msg_box_draw();
        font_lock(0xD);
        cx = pause_panel.anchor_x;
        h = pp_text_line_height();
        y = h * 2 + pause_panel.anchor_y;
        font_lock(0xA);
        w = str_width(lang_str(0x360));
        lh = pp_text_line_height();
        half = w / 2;
        panel_box(cx - half - 8, y - 4, half + cx + 8, lh * 2 + y + 4, 0);
        pause_panel.blit_shared = sound(1);
        pause_panel.blit_kind_8 = sound(3);
    }
}

PPRet pp_thunk_pause_panel_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pause_panel_setup((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pause_panel_setup = { "pause_panel_setup", 0x800B4FB0u, "i", 'v', 32, pp_thunk_pause_panel_setup, 'o' };
