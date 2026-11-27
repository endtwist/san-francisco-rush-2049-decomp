/*
 * options_screen_draw — draw callback of the options screen.
 *
 * In list mode (options_menu.list_mode == 1) it only draws the HUD options list. Otherwise it draws, with font 13 under the text lock, the title (or
 * the notice that the menu player's controller was removed) and then, in font 11, the visible rows of the option list (options_menu_rows,
 * options_list.scroll and visible_rows) with options_row_draw, and finally restores the fade, the text shadow and the depth.
 *
 * ROM: 0x8010AEAC (1652 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "native/lang_table.h"
#include "frontend/options_rows.h"
#include "render/rdl_text.h"
#include "frontend/text_native.h"
void pp_options_hud_list_draw(void);
void screen_fade_set(f32 amount);

void pp_text_shadow_set(u32 first, u32 second);

void pp_options_row_draw(s32 index, s32 x, s32 y, const char *label, const char *value);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

s32 pp_options_screen_draw(Blit *blit)
{
    u8 buf[128];
    s32 index;
    s32 y;
    s16 visible;
    const u8 *label;

    (void)blit;
    if (options_menu.list_mode == 1) {
        pp_options_hud_list_draw();
        return 1;
    }
    memset(buf, 0, sizeof buf);
    pp_text_depth_set(0.0f);
    nat_text_lock_take();
    pp_text_font_set(13);
    nat_text_lock_give();
    pp_text_color_set(1);
    if ((gstate & 8126464) && options_menu.controller_removed) {
        const RdlArg args[] = { { 'i', { .i = (s32)(menu_player + 1) } }, { 'p', { .p = lang_table_string(lang_text.strs, 233 * 4u) } }, { 0, { 0 } } };

        pp_text_sprintf(buf, fmt_options_title, args);
        pp_text_draw((s16)(160 - ((u32)pp_text_width(buf, (s16)-1) >> 1)), 10, buf);
    } else {
        label = lang_table_string(lang_text.strs, 50 * 4u);
        pp_text_draw((s16)(160 - ((u32)pp_text_width(label, (s16)-1) >> 1)), 10, label);
    }
    y = pp_text_line_height() * 2 + 10;
    nat_text_lock_take();
    pp_text_font_set(11);
    nat_text_lock_give();
    visible = 0;
    for (index = 0; index < 14; index++) {
        if (!NAT_AT(options_menu_rows, index).enabled || index < options_list.scroll || visible >= options_list.visible_rows)
            continue;
        pp_options_row_draw(index, 160, y, options_row_label(index), options_row_value(index));
        y = y + pp_text_line_height();
        visible++;
    }
    screen_fade_set(-1.0f);
    pp_text_shadow_set(text_defaults.menu_shadow_a, text_defaults.menu_shadow_b);
    pp_text_depth_set(-1.0f);
    return 1;
}
