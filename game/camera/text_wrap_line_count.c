/*
 * text_wrap_line_count — counts the lines a string takes when wrapped to a width.
 *
 * Same wrapping rule as text_draw_wrapped: leading spaces are dropped, a line ends at a carriage return, a line feed, the end of the string or at the
 * last space before the width is exceeded, where the width of each character is font_char_width plus the letter gap (text.char_gap) for non-space
 * characters. A leading 0xFF byte marks 16-bit characters. Returns the number of lines. The pointers of the original are offsets into the string; the
 * position of the last space is valid only once a space was seen.
 *
 * ROM: 0x800BDEBC (444 bytes)  text_wrap_line_count
 * ROM: 0x800BDEB0  text_gap_get
 */
#include "native/types.h"
#include "native/nat_buf.h"
s32 pp_font_char_width(u16 id);

static s8 text_gap_get(void);
s16 text_wrap_line_count(s16 width, const u8 *text);

static s8 text_gap_get(void)
{
    return (s8)text.char_gap;
}

s16 text_wrap_line_count(s16 width, const u8 *string)
{
    s32 start;         /* offsets into the string: the original's pointers */
    s16 lines;
    s32 step;
    s32 p;
    s16 ch;
    s16 w;
    s16 gap;
    s32 space = 0;     /* offset of the last space seen, valid when have_space */
    int have_space = 0;
    s8 wide = (s8)(string[0] == 255);

    if (wide) {
        start = 1;
        step = 2;
    } else {
        start = 0;
        step = 1;
    }
    gap = text_gap_get();
    w = 0;
    lines = 0;
    for (;;) {
        p = start;
        for (;;) {
            if (wide)
                ch = (s16)((string[p + 0] << 8) | string[p + 1]);
            else
                ch = string[p];
            if (ch == 32 && w == 0) {
                start += step;
                p = start;
                continue;
            }
            if (ch == 0)
                break;
            if (ch == 13)
                break;
            if (ch == 10)
                break;
            w = (s16)(w + pp_font_char_width((u16)ch));
            if (ch != 32) {
                w = (s16)(w + gap);
            } else if (!(have_space && space == p - step)) {
                space = p;
                have_space = 1;
            }
            p += step;
            if (width < w && have_space) {
                p = space;
                break;
            }
        }
        lines++;
        if (ch == 0 || lines == 32767)
            break;
        start = step + p;
        w = 0;
        have_space = 0;
    }
    return lines;
}
