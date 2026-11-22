/*
 * text_draw — draws a string at x, y with the current justification.
 *
 * Centres or right-aligns x on the string width when the horizontal justify word (0x80118E20) is 1 or 2, and centres y on half the line height when the
 * vertical word (0x80118E24) is 1, then draws the string.
 *
 * ROM: 0x800B71D4 (396 bytes)
 * Native: the justification words are justify / justify_v, the cursor is text.x / text.y (native/types.h). The string is a typed pointer that is only passed on to the
 * callees (it goes through the address map back to its N64 address for the registry calls).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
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

PPRet pp_thunk_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_draw((s16)a[0].v.i, (s16)a[1].v.i, (const u8 *)nat_ptr(a[2].v.i));
    return r;
}
const PPPortInfo pp_info_text_draw = { "text_draw", 0x800B71D4u, "iii", 'v', 32, pp_thunk_text_draw, 'g' };
