/*
 * text_draw — draws a string at x, y with the current justification.
 *
 * Centres or right-aligns x on the string width when the horizontal justify word (0x80118E20) is 1 or 2, and centres y on half the line height when the
 * vertical word (0x80118E24) is 1, then draws the string.
 *
 * ROM: 0x800B71D4 (396 bytes)
 */
#include "pp_rt.h"

void pp_text_draw(s16 x, s16 y, u32 object);

void pp_text_draw(s16 x, s16 y, u32 object)
{
    {
        if (pp_ld_s32(0x80118E20u) == 1)
            {
                x = (s16)((u32)x - (pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(object), pp_ai((u32)-1)) >> 1));
            }
        else
            if (pp_ld_s32(0x80118E20u) == 2)
                {
                    x = (s16)((u32)x - pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(object), pp_ai((u32)-1)));
                }
        if (pp_ld_s32(0x80118E24u) == 1)
            {
                y = (s16)(y - pp_div_s32((s16)pp_call_i(0x800B7128u, "", "object_bytes23_sum", 0), 2));
            }
        else
            if (pp_ld_s32(0x80118E24u) == 4)
                {
                    y = (s16)(y - (s16)pp_call_i(0x800B7128u, "", "object_bytes23_sum", 0));
                }
        if (x != -32768)
            pp_st_s16(0x80149D92u, x);
        if (y != -32768)
            pp_st_s16(0x80149D9Eu, y);
        pp_call_v(0x800B6BECu, "ii", "text_draw_string", 2, pp_ai(object), pp_ai((u32)-1));
    }
}

PPRet pp_thunk_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_draw((s16)a[0].v.i, (s16)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_text_draw = { "text_draw", 0x800B71D4u, "iii", 'v', 32, pp_thunk_text_draw, 'g' };
