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
 */
#include "pp_rt.h"

void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u32 text);

/* text_draw_wrapped @ 0x800BE078 */
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u32 text)
{
    {
        s16 line_height = (s16)pp_call_i(0x800B3F50u, "", "text_line_height", 0);
        s16 spacing = pp_ld_s8(0x80149B70u);
        s16 cursor_y = y;
        s16 bottom;
        s8 wide;
        s32 step;
        u32 line_start;
        u32 scan;
        u32 last_space;
        s16 line_width;
        s16 count;
        s16 pages;
        s16 skipped;
        s16 reserve;
        s16 ch;
        u8 saved_byte;
        if (pp_ld_s32(0x80118E24u) != 3)
            {
                s16 lines = (s16)pp_call_i(0x800BDEBCu, "ii", "text_wrap_line_count", 2, pp_ai((u32)width), pp_ai(text));
                if (pp_ld_s32(0x80118E24u) == 1)
                    cursor_y = (s16)(y - pp_div_s32(lines * line_height, 2));
                else
                    cursor_y = (s16)(y - lines * line_height);
            }
        bottom = (s16)(cursor_y + height);
        wide = (s8)(pp_ld_u8(text) == 255);
        line_start = text;
        if (wide)
            {
                line_start = text + 1 * 1u;
                step = 2;
            }
        else
            step = 1;
        line_width = 0;
        count = 0;
        last_space = 0;
        skipped = 0;
        if (page < 0)
            {
                pages = page;
                bottom = (s16)(bottom + line_height);
            }
        else
            pages = 0;
        if (pages < page)
            reserve = line_height;
        else
            reserve = 0;
        for (; ; )
            {
                scan = line_start;
                for (; ; )
                    {
                        if (wide)
                            ch = (s16)((pp_ld_u8(scan + 0 * 1u) << 8) | pp_ld_u8(scan + 1 * 1u));
                        else
                            ch = pp_ld_u8(scan + 0 * 1u);
                        if (ch == 32 && line_width == 0)
                            {
                                line_start += (u32)step * 1u;
                                scan = line_start;
                                continue;
                            }
                        if (ch == 0 || ch == 13 || ch == 10)
                            break;
                        line_width = (s16)(line_width + (s32)pp_call_i(0x800BDDFCu, "i", "font_char_width", 1, pp_ai((u16)ch)));
                        if (ch != 32)
                            line_width = (s16)(line_width + spacing);
                        else
                            if (last_space != scan - (u32)step * 1u)
                                last_space = scan;
                        if (width < line_width && last_space)
                            {
                                if (wide)
                                    count = (s16)(count - (s32)(scan - last_space) / 2);
                                else
                                    count = (s16)(count - (s32)(scan - last_space) / 1);
                                scan = last_space;
                                break;
                            }
                        count++;
                        scan += (u32)step * 1u;
                    }
                if (pages < page)
                    {
                        cursor_y = (s16)(cursor_y + line_height);
                    }
                else
                    if (skipped < skip_lines)
                        {
                            skipped++;
                        }
                    else
                        {
                            if (count > 0)
                                {
                                    s32 pixels;
                                    s16 draw_x;
                                    if (wide)
                                        {
                                            saved_byte = pp_ld_u8(line_start + (u32)-1 * 1u);
                                            pp_st_u8(line_start + (u32)-1 * 1u, 255);
                                        }
                                    pixels = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(line_start - (u32)(wide ? 1 : 0) * 1u), pp_ai((u32)count));
                                    if (pp_ld_s32(0x80118E20u) == 1)
                                        draw_x = (s16)(x - (pixels >> 1));
                                    else
                                        if (pp_ld_s32(0x80118E20u) == 2)
                                            draw_x = (s16)(x - pixels);
                                        else
                                            draw_x = x;
                                    if (draw_x != -32768)
                                        pp_st_s16(0x80149D92u, draw_x);
                                    if (cursor_y != -32768)
                                        pp_st_s16(0x80149D9Eu, cursor_y);
                                    pp_call_v(0x800B6BECu, "ii", "text_draw_string", 2, pp_ai(line_start - (u32)(wide ? 1 : 0) * 1u), pp_ai((u32)count));
                                    if (wide)
                                        pp_st_u8(line_start + (u32)-1 * 1u, saved_byte);
                                }
                            cursor_y = (s16)(cursor_y + line_height);
                            skipped++;
                        }
                if (ch == 0)
                    break;
                line_start = scan + (u32)step * 1u;
                if (bottom - line_height - reserve < cursor_y)
                    {
                        pages++;
                        cursor_y = y;
                        if (page < pages)
                            break;
                        if (pages == page)
                            reserve = 0;
                    }
                count = 0;
                line_width = 0;
                last_space = 0;
            }
    }
}

PPRet pp_thunk_text_draw_wrapped(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_draw_wrapped((s16)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (s16)a[3].v.i, (s16)a[4].v.i, (s16)a[5].v.i, a[6].v.i);
    return r;
}
const PPPortInfo pp_info_text_draw_wrapped = { "text_draw_wrapped", 0x800BE078u, "iiiiiii", 'v', 32, pp_thunk_text_draw_wrapped, 'g' };
