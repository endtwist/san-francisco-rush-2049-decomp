/*
 * text_ellipsize_to_width — copies a text string, shortening it to fit a pixel width.
 *
 * Despite its name it does not track or update a race position. It copies src to dst. If src is wider than maxWidth pixels
 * it keeps the start, an ellipsis (the string at 0x80121DE8) and the last two
 * characters, and cuts characters out of the middle until the result fits. A
 * wide-character string (first byte 255, two bytes per character) is cut two bytes
 * at a time. text_width, text_strcpy and text_strcat do the measuring and copying;
 * the byte at 0x80149B70 is an extra pixel margin.
 *
 * ROM: 0x800BE7BC (484 bytes)
 * Native: dst and src are `u8 *` into windows of the bytes at their N64 addresses (native/nat_buf.h, mapped for the registry calls); the 24-byte frame buffer is a
 * local array (nat_frame_local gives it its frame address for the callees that still take N64 addresses). The ellipsis is the string in arr_80121DDC (a model
 * member typed f32; its bytes are the string).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth);

void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth)
{
    u8 buf[24];
    u32 buf_addr;
    s32 width;
    s32 wide;
    s32 len;
    s32 room;
    u8 *p;
    u32 ellipsis = nat_map_n64(&arr_80121DDC[3]);

    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, sizeof buf, 24, 0);
    width = text_width(nat_map_n64(src), -1);
    if (maxWidth >= width) {
        text_strcpy(nat_map_n64(dst), nat_map_n64(src));
        nat_local_release(buf);
        return;
    }
    wide = dst[0] == 255;
    text_strcpy(nat_map_n64(dst), nat_map_n64(src));
    len = text_char_count(nat_map_n64(dst));
    if (len < 2) {
        nat_local_release(buf);
        return;
    }
    len = len - 2;
    if (wide) {
        buf[0] = 255;
        text_strcat(buf_addr, ellipsis);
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
        text_strcpy(buf_addr, ellipsis);
        p = dst + (u32)len;
        text_strcat(buf_addr, nat_map_n64(p));
        *p = 0;
    }
    room = maxWidth - text_width(buf_addr, -1);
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
        width = text_width(nat_map_n64(dst), -1);
    }
    text_strcat(nat_map_n64(dst), buf_addr);
    nat_local_release(buf);
}

PPRet pp_thunk_text_ellipsize_to_width(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin2 x;
    u8 *d, *s;

    nat_win2_open(&x, a[0].v.i, NAT_WIN, a[1].v.i, NAT_WIN, &d, &s);
    nat_win_map(&x.w[0]);
    if (!x.shared) {
        nat_win_map(&x.w[1]);
    }
    pp_text_ellipsize_to_width(d, s, (s16)a[2].v.i);
    if (!x.shared) {
        nat_win_unmap(&x.w[1]);
    }
    nat_win_unmap(&x.w[0]);
    nat_win2_close(&x);
    return r;
}
const PPPortInfo pp_info_text_ellipsize_to_width = { "text_ellipsize_to_width", 0x800BE7BCu, "iii", 'v', 32, pp_thunk_text_ellipsize_to_width, 'g' };
