/*
 * text_draw — draws a string at x, y with the current justification.
 *
 * Centres or right-aligns x on the string width when the horizontal justification (justify) is 1 or 2, and centres y on half the line height (or
 * aligns it to the full line height) when the vertical justification (justify_v) is 1 (4). The position becomes text.x / text.y (-32768 keeps the
 * current coordinate) and the string is drawn.
 *
 * ROM: 0x800B71D4 (396 bytes)
 */
#include "native/types.h"
#include "frontend/text_native.h"

void pp_text_draw_string(const u8 *str, s16 len);    /* text_draw_string.c */
s16 pp_object_bytes23_sum(void);                     /* objects/object_bytes23_sum.c */

void pp_text_draw(s16 x, s16 y, const u8 *object)
{
    if (justify == 1)
        x = (s16)((u32)x - ((u32)pp_text_width(object, -1) >> 1));
    else if (justify == 2)
        x = (s16)((u32)x - (u32)pp_text_width(object, -1));
    if (justify_v == 1)
        y = (s16)(y - (s16)pp_object_bytes23_sum() / 2);
    else if (justify_v == 4)
        y = (s16)(y - (s16)pp_object_bytes23_sum());
    if (x != -32768)
        text.x = x;
    if (y != -32768)
        text.y = y;
    pp_text_draw_string(object, -1);
}
