/*
 * text_draw_wrapped — draws a text block wrapped to a width, with paging.
 *
 * Takes a position, width, height, a page number and a number of lines to skip
 * and the string (a leading 0xFF byte marks 16-bit characters). It counts the
 * lines with text_wrap_line_count, places the first line from the vertical
 * alignment word 0x80118E24 (1 centres, otherwise the block ends at y) and breaks
 * lines at spaces using font_char_width plus the letter gap 0x80149B70. Each
 * line is drawn with text_draw_string at an x chosen by the horizontal
 * alignment word 0x80118E20 (1 centre, 2 right) through the cursor words
 * 0x80149D92 and 0x80149D9E.
 *
 * ROM: 0x800BE078 (1084 bytes)
 * Native: the alignment words are justify (horizontal) and justify_v, the letter gap is text.char_gap, the cursor is text.x / text.y; the string is a `u8 *` into a window of
 * the bytes at its N64 address (native/nat_buf.h): the byte before a 16-bit line is set to 0xFF for the width and draw calls and restored, so the window is writable and
 * mapped back to addresses for the callees.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "rom_calls.h"
#undef text_wrap_line_count
s16 text_wrap_line_count(s16 width, const u8 *string);
s16 pp_text_line_height(void);
s32 pp_font_char_width(u16 id);

#undef text_draw_wrapped /* rom_calls.h: the registry call macro of this function */
s32 pp_text_width(const u8 *str, s16 maxlen);        /* frontend/text_width.c */
void pp_text_draw_string(const u8 *str, s16 len);    /* frontend/text_draw_string.c */

void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str)
{
    s16 line_height = (s16)pp_text_line_height();
    s16 spacing = (s8)text.char_gap;
    s16 cursor_y = y;
    s16 bottom;
    s8 wide;
    s32 step;
    u8 *line_start;
    u8 *scan;
    u8 *last_space;
    s16 line_width;
    s16 count;
    s16 pages;
    s16 skipped;
    s16 reserve;
    s16 ch;
    u8 saved_byte = 0;

    if ((s32)justify_v != 3) {
        s16 lines = (s16)text_wrap_line_count(width, (const u8 *)(str));

        if ((s32)justify_v == 1)
            cursor_y = (s16)(y - pp_div_s32(lines * line_height, 2));
        else
            cursor_y = (s16)(y - lines * line_height);
    }
    bottom = (s16)(cursor_y + height);
    wide = (s8)(str[0] == 255);
    line_start = str;
    if (wide) {
        line_start = str + 1;
        step = 2;
    } else {
        step = 1;
    }
    line_width = 0;
    count = 0;
    last_space = NULL;
    skipped = 0;
    if (page < 0) {
        pages = page;
        bottom = (s16)(bottom + line_height);
    } else {
        pages = 0;
    }
    if (pages < page)
        reserve = line_height;
    else
        reserve = 0;
    for (;;) {
        scan = line_start;
        for (;;) {
            if (wide)
                ch = (s16)((scan[0] << 8) | scan[1]);
            else
                ch = scan[0];
            if (ch == 32 && line_width == 0) {
                line_start += step;
                scan = line_start;
                continue;
            }
            if (ch == 0 || ch == 13 || ch == 10)
                break;
            line_width = (s16)(line_width + pp_font_char_width((u16)ch));
            if (ch != 32)
                line_width = (s16)(line_width + spacing);
            else if (last_space != scan - step)
                last_space = scan;
            if (width < line_width && last_space != NULL) {
                if (wide)
                    count = (s16)(count - (s32)(scan - last_space) / 2);
                else
                    count = (s16)(count - (s32)(scan - last_space) / 1);
                scan = last_space;
                break;
            }
            count++;
            scan += step;
        }
        if (pages < page) {
            cursor_y = (s16)(cursor_y + line_height);
        } else if (skipped < skip_lines) {
            skipped++;
        } else {
            if (count > 0) {
                s32 pixels;
                s16 draw_x;
                u8 *drawn = line_start - (wide ? 1 : 0);

                if (wide) {
                    saved_byte = line_start[-1];
                    line_start[-1] = 255;
                }
                pixels = pp_text_width(drawn, count);
                if ((s32)justify == 1)
                    draw_x = (s16)(x - (pixels >> 1));
                else if ((s32)justify == 2)
                    draw_x = (s16)(x - pixels);
                else
                    draw_x = x;
                if (draw_x != -32768)
                    text.x = draw_x;
                if (cursor_y != -32768)
                    text.y = cursor_y;
                pp_text_draw_string(drawn, count);
                if (wide)
                    line_start[-1] = saved_byte;
            }
            cursor_y = (s16)(cursor_y + line_height);
            skipped++;
        }
        if (ch == 0)
            break;
        line_start = scan + step;
        if (bottom - line_height - reserve < cursor_y) {
            pages++;
            cursor_y = y;
            if (page < pages)
                break;
            if (pages == page)
                reserve = 0;
        }
        count = 0;
        line_width = 0;
        last_space = NULL;
    }
}

PPRet pp_thunk_text_draw_wrapped(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin w;
    u8 *str;

    str = nat_win_open(&w, a[6].v.i, NAT_WIN);
    nat_win_map(&w);
    pp_text_draw_wrapped((s16)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (s16)a[3].v.i, (s16)a[4].v.i, (s16)a[5].v.i, str);
    nat_win_unmap(&w);
    nat_win_close(&w);
    return r;
}
const PPPortInfo pp_info_text_draw_wrapped = { "text_draw_wrapped", 0x800BE078u, "iiiiiii", 'v', 32, pp_thunk_text_draw_wrapped, 'g' };
