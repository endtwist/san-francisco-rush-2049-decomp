/*
 * text_ellipsize_to_width — copies a text string, shortening it to fit a pixel width.
 *
 * Despite its name it does not track or update a race position. It copies src to dst. If src is wider than maxWidth pixels it keeps the start, an
 * ellipsis (a string constant) and the last two characters, and cuts characters out of the middle until the result fits. A wide-character
 * string (first byte 255, two bytes per character) is cut two bytes at a time. text_width, text_strcpy and text_strcat do the measuring and copying;
 * the text margin setting is an extra pixel margin.
 *
 * ROM: 0x800BE7BC (484 bytes)
 * The text functions are the typed pp_text_* ones. The ellipsis is the string in debris_accel (a model member typed f32; its bytes are the string).
 *
 * dc-direct: 0x800B3FA4=game/frontend/text_width.c, 0x800BE6A4=game/frontend/text_strcpy.c, 0x800BE4F0=game/frontend/text_strcat.c, 0x800BE744=game/frontend/text_char_count.c
 */
#include "frontend/text_native.h"

u8 *pp_text_strcpy(u8 *destination, const u8 *source);
u8 *pp_text_strcat(u8 *destination, const u8 *source);
s32 pp_text_char_count(const u8 *string);

void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth);

void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth)
{
    u8 buf[24];
    s32 width;
    s32 wide;
    s32 len;
    s32 room;
    u8 *p;
    const u8 *ellipsis = (const u8 *)&debris_accel[3];

    memset(buf, 0, sizeof buf);
    width = pp_text_width(src, -1);
    if (maxWidth >= width) {
        pp_text_strcpy(dst, src);
        return;
    }
    wide = dst[0] == 255;
    pp_text_strcpy(dst, src);
    len = pp_text_char_count(dst);
    if (len < 2) {
        return;
    }
    len = len - 2;
    if (wide) {
        buf[0] = 255;
        pp_text_strcat(buf, ellipsis);
        p = dst + (u32)(len * 2);
        buf[7] = p[1];
        buf[8] = p[2];
        buf[9] = p[3];
        buf[10] = p[4];
        buf[11] = 0;
        buf[12] = 0;
        p[1] = 0;
        p[2] = 0;
    } else {
        pp_text_strcpy(buf, ellipsis);
        p = dst + (u32)len;
        pp_text_strcat(buf, p);
        *p = 0;
    }
    room = maxWidth - pp_text_width(buf, -1);
    while (room - (s8)text.char_gap < width) {
        len--;
        if (wide) {
            dst[len * 2 + 1] = 0;
            dst[len * 2 + 2] = 0;
        } else {
            dst[len] = 0;
        }
        if (len == 0) {
            break;
        }
        width = pp_text_width(dst, -1);
    }
    pp_text_strcat(dst, buf);
}
