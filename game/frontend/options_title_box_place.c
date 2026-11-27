/*
 * options_title_box_place — places the title box of the options page.
 *
 * Selects font 13 under the text lock, builds the title text (the controller-removed notice with the menu player's number when
 * options_menu.controller_removed is set, otherwise the options title string) and measures it. It then moves options_menu.title_box with
 * ui_box_move_record, or creates it with ui_box_create, centred at x 152 and y 6 and as wide as the text plus margins.
 *
 * ROM: 0x800DA174 (332 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"
#include "native/lang_table.h"
#include "render/rdl_text.h"
#include "frontend/text_native.h"

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

void pp_options_title_box_place(void)
{
    u8 buf[0x44];
    u32 w, v;
    s32 half;

    memset(buf, 0, sizeof buf);
    nat_text_lock_take();
    pp_text_font_set(13);
    nat_text_lock_give();
    if (options_menu.controller_removed != 0) {
        const RdlArg args[] = { { 'i', { .i = (s32)((u32)menu_player + 1u) } }, { 'p', { .p = lang_table_string(lang_text.strs, 0x3A4) } }, { 0, { 0 } } };

        pp_text_sprintf(buf, fmt_options_box, args);
        w = (u32)pp_text_width(buf, -1);
    } else {
        w = (u32)pp_text_width(lang_table_string(lang_text.strs, 0xC8), -1);
    }
    half = (s32)w / 2;
    if (options_menu.title_box != NULL) {
        v = (u32)pp_text_line_height();
        pp_ui_box_move_record(options_menu.title_box, (s32)(u32)(0x98 - half), 6, (s32)(u32)(half + 0xA8), (s32)(v + 14));
    } else {
        v = (u32)pp_text_line_height();
        options_menu.title_box = pp_ui_box_create((u32)(0x98 - half), 6, (u32)(half + 0xA8), v + 14, 0xB0, 0, 0, 0);
    }
}
