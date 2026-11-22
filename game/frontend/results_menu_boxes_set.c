/*
 * results_menu_boxes_set — creates the boxes of the results menu rows.
 *
 * Loads the font resources if needed (res_slot_find, res_request, res_slot_activate), measures each of the seven row labels with text_width and creates a box per enabled row (results_menu_row_enabled) with
 * ui_box_create; the rows' heights come from text_line_height and the letter spacing is set around the measuring.
 *
 * ROM: 0x800F857C (464 bytes)
 * Native: the font selection the original inlined is the same code as text_font_set on text.font / text.font_slot / text.tex_slot; the row labels are `const u8 *`
 * from the language string tables (native/nat_str.h) passed to text_width as addresses; the lock is arr_801461C0[4].
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_str.h"
#include "rom_calls.h"
s16 pp_text_line_height(void);
void pp_res_slot_activate(s32 index);
s32 pp_res_slot_find(s32 arg0, s8 arg1);
arr_80116DE4_t * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
void pp_text_font_tables_refresh(s32 force);
s8 pp_text_spacing_set(s8 value);
void pp_ui_boxes_release_all(s32 arg0);
s32 pp_results_menu_row_enabled(s32 row);
s32 pp_text_width(const u8 *str, s16 maxlen);

void pp_results_menu_boxes_set(s32 mode);

/* the body of text_font_set that the original has inlined: selects the font and loads its two resources */
static s32 font_select(s32 selection)
{
    s8 old = text.font;

    text.font = (s8)selection;
    if (selection != -1) {
        text.font_slot = pp_res_slot_find(text.font + 38, -1);
        if (text.font_slot < 0) {
            text.font_slot = res_request(text.font + 38, 0, 0, 1, 0);
            pp_res_slot_activate(text.font_slot);
        }
        text.tex_slot = pp_res_slot_find(text.font + 22, -1);
        if (text.tex_slot < 0) {
            text.tex_slot = res_request(text.font + 22, 0, 0, 0, unk_80114740);
            pp_res_slot_activate(text.tex_slot);
        }
        pp_text_font_tables_refresh(old != selection);
    }
    if (selection == 0) {
        pp_text_spacing_set(1);
    }
    return old;
}

void pp_results_menu_boxes_set(s32 mode)
{
    u32 lock = nat_map_n64(&arr_801461C0[4]);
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
        rom_osRecvMesg(lock, 0, 1);
        font_select(13);
        rom_osSendMesg(lock, 0, 0);
        width = pp_text_width(nat_str_entry(lang_text.strs, 252), -1);
        x = unk_80114724;
        y = unk_80114725;
        h = (s16)pp_text_line_height();
        pp_ui_box_create(x - width / 2 - 8, y - 4, width / 2 + x + 8, h + y + 4, 176, 0, 0, 0);
        rom_osRecvMesg(lock, 0, 1);
        font_select(10);
        rom_osSendMesg(lock, 0, 0);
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
