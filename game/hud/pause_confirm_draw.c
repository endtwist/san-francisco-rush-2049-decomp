/*
 * pause_confirm_draw — blit callback of the pause confirm panel.
 *
 * Visible only while the pause kind walk_disable is 7 or more (updating the blit's hide byte and UpdateBlit when that changes). Draws the heading (a
 * language string of lang_text.strs) centred at (pause_panel, pause_panel.anchor_y + two lines), and below it two choices (entries of the language
 * string table), one a quarter width left of centre and one a quarter right, the selected one (pause_menu_flip) in colour 1 and the other in colour
 * 0x16. The blit is a `Blit *`; the lock is ghost_port_status[4].
 *
 * ROM: 0x8010B9C8 (700 bytes)
 */
#include "native/types.h"
#include "native/nat_str.h"
#include "frontend/text_native.h"
#include "hud/blit_native.h"

s32 pp_pause_confirm_draw(Blit *blt);

/* draws the string centred on x */
static void draw_centred(s32 x, s32 y, const u8 *str)
{
    u32 w = (u32)pp_text_width(str, -1);

    pp_text_draw((s16)((s16)x - (s32)(w >> 1)), (s16)y, str);
}

s32 pp_pause_confirm_draw(Blit *blt)
{
    const u8 *heading;
    const u8 *choices;
    s32 hv = walk_disable < 7;
    s32 hide = blt->hide;
    s32 x;
    s32 y;
    s32 w;

    if (hv != hide) {
        blt->hide = (s8)(u8)hv;
        pp_UpdateBlit(blt);
        hide = blt->hide;
    }
    if (hide != 0) return 1;
    heading = nat_str_entry(lang_text.strs, 0x360);
    pp_text_depth_set(0.0f);
    pp_text_font_set_locked(0xD);
    x = pause_panel.anchor_x;
    y = pp_text_line_height() * 2 + pause_panel.anchor_y;
    pp_text_font_set_locked(0xA);
    pp_text_color_set(1);
    draw_centred(x, y, heading);
    y += pp_text_line_height();
    w = (s32)pp_text_width(heading, -1);
    choices = (const u8 *)lang_text.strings + (u32)nat_be16(lang_text.header, 0x30) * 4;
    x = pause_panel.anchor_x - w / 4;
    pp_text_color_set(pause_menu_flip ? 0x16 : 1);
    draw_centred(x, y, nat_str_entry(choices, 0));
    x = pause_panel.anchor_x + w / 4;
    pp_text_color_set(pause_menu_flip ? 1 : 0x16);
    draw_centred(x, y, nat_str_entry(choices, 4));
    pp_text_depth_set(-1.0f);
    return 1;
}
