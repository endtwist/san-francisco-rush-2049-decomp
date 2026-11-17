/*
 * text_wrap_line_count — counts the lines a string takes when wrapped to a width.
 *
 * Same wrapping rule as text_draw_wrapped: leading spaces are dropped, a line
 * ends at a carriage return, a line feed, the end of the string or at the last
 * space before the width is exceeded, where the width of each character is
 * font_char_width plus the letter gap (text_gap_get, byte 0x80149B70) for
 * non-space characters. A leading 0xFF byte marks 16-bit characters. Returns the
 * number of lines.
 *
 * ROM: 0x800BDEBC (444 bytes)  text_wrap_line_count
 * ROM: 0x800BDEB0  text_gap_get
 */
#include "pp_rt.h"

static s8 pp_text_gap_get(void);
s16 pp_text_wrap_line_count(s16 width, u32 text);

static /* text_gap_get @ 0x800BDEB0 */
s8 pp_text_gap_get(void)
{
    {
        return pp_ld_s8(0x80149B70u);
    }
}

/* text_wrap_line_count @ 0x800BDEBC */
s16 pp_text_wrap_line_count(s16 width, u32 text)
{
    {
        u32 start;
        s16 lines;
        s32 step;
        u32 p;
        s16 ch;
        s16 w;
        s16 n;
        s16 gap;
        u32 space;
        s8 wide;
        wide = (s8)(pp_ld_u8(text) == 255);
        if (wide)
            {
                start = text + 1 * 1u;
                step = 2;
            }
        else
            {
                start = text;
                step = 1;
            }
        gap = pp_text_gap_get();
        w = 0;
        n = 0;
        lines = 0;
        space = 0;
        for (; ; )
            {
                p = start;
                for (; ; )
                    {
                        if (wide)
                            {
                                ch = (s16)((pp_ld_u8(p + 0 * 1u) << 8) | pp_ld_u8(p + 1 * 1u));
                            }
                        else
                            {
                                ch = pp_ld_u8(p);
                            }
                        if (ch == 32 && w == 0)
                            {
                                start += (u32)step * 1u;
                                p = start;
                                continue;
                            }
                        if (ch == 0)
                            {
                                break;
                            }
                        if (ch == 13)
                            {
                                break;
                            }
                        if (ch == 10)
                            {
                                break;
                            }
                        w = (s16)(w + (s32)pp_call_i(0x800BDDFCu, "i", "font_char_width", 1, pp_ai((u16)ch)));
                        if (ch != 32)
                            {
                                w = (s16)(w + gap);
                            }
                        else
                            if (space != p - (u32)step * 1u)
                                {
                                    space = p;
                                }
                        p += (u32)step * 1u;
                        if (width < w && space != 0)
                            {
                                p = space;
                                break;
                            }
                        n++;
                    }
                if (start)
                    {
                    }
                lines++;
                if (ch == 0 || lines == 32767)
                    {
                        break;
                    }
                start = (u32)step * 1u + p;
                n = 0;
                w = 0;
                space = 0;
            }
        return lines;
    }
}

PPRet pp_thunk_text_wrap_line_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_text_wrap_line_count((s16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_text_wrap_line_count = { "text_wrap_line_count", 0x800BDEBCu, "ii", 'i', 16, pp_thunk_text_wrap_line_count, 'g' };
