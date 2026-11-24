/*
 * prompt_box_title_draw — draws the title of a prompt box slot.
 *
 * Helper of prompt_box_update: draws the string buffer (third argument) with text_draw_wrapped as the title of the slot rectangle prompt_boxes[row * 2
 * + col] (x, y, width and height are its arg[0 .. 3]).
 *
 * ROM: 0x800DC88C (264 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_locks.h"
#include "frontend/text_native.h"
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

void pp_prompt_box_title_draw(s32 row, s32 col, const u8 *buf)
{
    const PromptBox *r;
    s32 w, h;

    nat_font_set_locked(11);
    pp_text_color_set(1);
    r = &NAT_AT(prompt_boxes, row * 2 + col);
    w = r->arg[2];
    h = r->arg[3];
    justify = 1;
    justify_v = 1;
    pp_text_draw_wrapped((s32)(s16)(w / 2 + r->arg[0]), (s32)(s16)(h / 2 + r->arg[1]), w, h, -1, 0, (u8 *)buf);
    justify_v = 3;
    justify = 0;
}
