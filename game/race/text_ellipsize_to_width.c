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
 */
#include "pp_rt.h"

void pp_text_ellipsize_to_width(u32 dst, u32 src, s16 maxWidth);



void pp_text_ellipsize_to_width(u32 dst, u32 src, s16 maxWidth)
{
    PP_FRAME(_fp, 24);
    {
        s32 width;
        s32 wide;
        s32 len;
        s32 room;
        u32 p;
        s32 n;
        s32 q0;
        s32 q1;
        s32 q2;
        s32 q3;
        width = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(src), pp_ai((u32)(s16)-1));
        if (maxWidth >= width)
            {
                pp_call_i(0x800BE6A4u, "ii", "text_strcpy", 2, pp_ai(dst), pp_ai(src));
                return;
            }
        wide = pp_ld_u8(dst) == 255;
        pp_call_i(0x800BE6A4u, "ii", "text_strcpy", 2, pp_ai(dst), pp_ai(src));
        len = (s32)pp_call_i(0x800BE744u, "i", "text_char_count", 1, pp_ai(dst));
        if (len < 2)
            {
                return;
            }
        len = len - 2;
        if (wide)
            {
                pp_st_u8(_fp + 0 + 0 * 1u, 255);
                pp_call_i(0x800BE4F0u, "ii", "text_strcat", 2, pp_ai(_fp + 0), pp_ai(0x80121DE8u));
                p = dst + (u32)(len * 2) * 1u;
                pp_st_u8(_fp + 0 + 7 * 1u, pp_ld_u8(p + 1 * 1u));
                pp_st_u8(_fp + 0 + 8 * 1u, pp_ld_u8(p + 2 * 1u));
                pp_st_u8(_fp + 0 + 9 * 1u, pp_ld_u8(p + 3 * 1u));
                pp_st_u8(_fp + 0 + 10 * 1u, pp_ld_u8(p + 4 * 1u));
                pp_st_u8(_fp + 0 + 11 * 1u, 0);
                pp_st_u8(_fp + 0 + 12 * 1u, 0);
                pp_st_u8(p + 1 * 1u, 0);
                pp_st_u8(p + 2 * 1u, 0);
            }
        else
            {
                pp_call_i(0x800BE6A4u, "ii", "text_strcpy", 2, pp_ai(_fp + 0), pp_ai(0x80121DE8u));
                p = dst + (u32)len * 1u;
                pp_call_i(0x800BE4F0u, "ii", "text_strcat", 2, pp_ai(_fp + 0), pp_ai(p));
                pp_st_u8(p, 0);
            }
        room = maxWidth - (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(_fp + 0), pp_ai((u32)(s16)-1));
        n = len * 0 - 1;
        while (room - pp_ld_s8(0x80149B70u) < width)
            {
                len--;
                if (wide)
                    {
                        pp_st_u8(dst + (u32)(len * 2 + 1) * 1u, 0);
                        pp_st_u8(dst + (u32)(len * 2 + 2) * 1u, 0);
                    }
                else
                    {
                        pp_st_u8(dst + (u32)len * 1u, 0);
                    }
                if (len == 0)
                    {
                        break;
                    }
                width = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(dst), pp_ai((u32)(s16)n));
            }
        pp_call_i(0x800BE4F0u, "ii", "text_strcat", 2, pp_ai(dst), pp_ai(_fp + 0));
    }
}

PPRet pp_thunk_text_ellipsize_to_width(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_ellipsize_to_width(a[0].v.i, a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_text_ellipsize_to_width = { "text_ellipsize_to_width", 0x800BE7BCu, "iii", 'v', 32, pp_thunk_text_ellipsize_to_width, 'g' };
