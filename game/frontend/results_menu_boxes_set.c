/*
 * results_menu_boxes_set — creates the boxes of the results menu rows.
 *
 * When the mode changes it releases the boxes of the old mode (ui_boxes_release_all after mode 1). For mode 1 it measures the title (font 13) and
 * creates its box, then measures the label of every enabled row (results_menu_row_enabled; font 10) and creates one box as wide as the widest label
 * and as high as the enabled rows.
 *
 * ROM: 0x800F857C (464 bytes)
 */
#include "native/types.h"
#include "native/lang_table.h"
#include "native/nat_locks.h"
#include "frontend/text_native.h"
void ui_boxes_release_all(s32 arg0);
s32 pp_results_menu_row_enabled(s32 row);

void pp_results_menu_boxes_set(s32 mode)
{
    s32 width;
    s32 x;
    s32 y;
    s32 h;
    s32 count;
    s32 i;

    if (mode == results_menu.mode) {
        return;
    }
    if (results_menu.mode == 1) {
        ui_boxes_release_all(0);
    }
    results_menu.mode = mode;
    if (results_menu.mode == 1) {
        nat_font_set_locked(13);
        width = pp_text_width(lang_table_string(lang_text.strs, 252), -1);
        x = results_menu_x;
        y = results_menu_y;
        h = (s16)pp_text_line_height();
        pp_ui_box_create(x - width / 2 - 8, y - 4, width / 2 + x + 8, h + y + 4, 176, 0, 0, 0);
        nat_font_set_locked(10);
        width = 0;
        count = 0;
        for (i = 0; i < 7; i++) {
            if (pp_results_menu_row_enabled(i) == 1) {
                y = pp_text_width(lang_table_string(lang_text.strings, (u32)(nat_be16(lang_text.header, 90) + i) * 4u), -1);
                count++;
                if (width < y) {
                    width = y;
                }
            }
        }
        h = (s16)pp_text_line_height();
        pp_ui_box_create(x - width / 2 - 8, 114, width / 2 + x + 8, h * count + 122, 176, 0, 0, 0);
    }
}
