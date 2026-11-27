/*
 * prompt_box_title_two_options_draw — draws a prompt box slot with a title and two option lines.
 *
 * Helper of prompt_box_update. The slot rectangle prompt_boxes[row * 2 + col] gets its title (drawn with text_draw_wrapped) and two option lines (a
 * language string and the menu string the lang_text header names). The first is highlighted unless flag is set, the second when it is.
 *
 * ROM: 0x800DCDF4 (692 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/lang_table.h"
#include "native/nat_locks.h"
#include "frontend/text_native.h"
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

void pp_prompt_box_title_two_options_draw(s32 flag, s32 row, s32 col, const u8 *buf)
{
    const PromptBox *r;
    s32 w, h, n, cx, base;

    pp_text_color_set(1);
    nat_font_set_locked(11);
    r = &NAT_AT(prompt_boxes, row * 2 + col);
    w = r->arg[2];
    h = r->arg[3] - 40;
    justify = 1;
    justify_v = 1;
    pp_text_draw_wrapped((s32)(s16)(w / 2 + r->arg[0]), (s32)(s16)(h / 2 + r->arg[1] + 20), w, (s32)(s16)h, -1, 0, (u8 *)buf);
    n = pp_text_line_height();
    cx = r->arg[2] / 2 + r->arg[0];
    base = r->arg[3] + r->arg[1] - n * 3;
    nat_font_set_locked(flag ? 11 : 10);
    pp_text_color_set(flag ? 1 : 0x16);
    pp_text_draw((s32)(s16)cx, (s32)(s16)(base - (flag ? 0 : 1) + n), lang_table_string(lang_text.strs, 0x3B0));
    nat_font_set_locked(flag ? 10 : 11);
    pp_text_color_set(flag ? 0x16 : 1);
    pp_text_draw((s32)(s16)cx, (s32)(s16)(base - (flag ? 1 : 0)), lang_table_string(lang_text.strings, (u32)nat_be16(lang_text.header, 0x32) * 4u));
    justify_v = 3;
    justify = 0;
}
