/*
 * results_menu_boxes_set — creates the boxes of the results menu rows.
 *
 * Loads the font resources if needed (res_slot_find, res_request, res_slot_activate), measures each of the seven row labels with text_width and creates a box per enabled row (results_menu_row_enabled) with
 * ui_box_create; the rows' heights come from text_line_height and the letter spacing is set around the measuring.
 *
 * ROM: 0x800F857C (464 bytes)
 * Native: the font selection the original inlined is text_font_set (nat_font_set_locked); the row labels are `const u8 *`
 * from the language string tables (native/nat_str.h) passed to text_width.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_str.h"
#include "native/nat_locks.h"
#include "rom_calls.h"
s16 pp_text_line_height(void);
arr_80116DE4_t * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
void pp_ui_boxes_release_all(s32 arg0);
s32 pp_results_menu_row_enabled(s32 row);
s32 pp_text_width(const u8 *str, s16 maxlen);

void pp_results_menu_boxes_set(s32 mode);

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
        pp_ui_boxes_release_all(0);
    }
    results_menu.mode = mode;
    if (results_menu.mode == 1) {
        nat_font_set_locked(13);
        width = pp_text_width(nat_str_entry(lang_text.strs, 252), -1);
        x = unk_80114724;
        y = unk_80114725;
        h = (s16)pp_text_line_height();
        pp_ui_box_create(x - width / 2 - 8, y - 4, width / 2 + x + 8, h + y + 4, 176, 0, 0, 0);
        nat_font_set_locked(10);
        width = 0;
        count = 0;
        for (i = 0; i < 7; i++) {
            if (pp_results_menu_row_enabled(i) == 1) {
                y = pp_text_width(nat_str_entry(lang_text.strings, (u32)(nat_be16(lang_text.header, 90) + i) * 4u), -1);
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

PPRet pp_thunk_results_menu_boxes_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_results_menu_boxes_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_results_menu_boxes_set = { "results_menu_boxes_set", 0x800F857Cu, "i", 'v', 32, pp_thunk_results_menu_boxes_set, 'g' };
