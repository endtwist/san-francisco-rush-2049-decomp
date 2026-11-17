/*
 * text_char_count — counts the characters of a text string.
 *
 * A string starting with 0xFF is read two bytes at a time up to a zero pair, any other string one byte at a time up to a zero byte. Returns the count.
 *
 * ROM: 0x800BE744 (120 bytes)
 */
#include "pp_rt.h"

s32 pp_text_char_count(u32 string);

s32 pp_text_char_count(u32 string)
{
    {
        s32 count = 0;
        u32 cursor = string;
        if (pp_ld_u8(cursor) == 255)
            {
                cursor++;
                while (pp_ld_u8(cursor + 0 * 1u) || pp_ld_u8(cursor + 1 * 1u))
                    {
                        cursor += 2 * 1u;
                        count++;
                    }
            }
        else
            {
                while (pp_ld_u8(cursor++))
                    {
                        count++;
                    }
            }
        return count;
    }
}

PPRet pp_thunk_text_char_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_text_char_count(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_char_count = { "text_char_count", 0x800BE744u, "i", 'i', 32, pp_thunk_text_char_count, 'g' };
