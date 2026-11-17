/*
 * text_byte_len — length in bytes of a text string, counting at most max characters.
 *
 * A string starting with 0xFF is two bytes per character and ends at a zero pair; any other string is one byte per character and ends at a zero byte.
 *
 * ROM: 0x800B66B0 (152 bytes)
 */
#include "pp_rt.h"

s32 pp_text_byte_len(u32 str, s16 max);

s32 pp_text_byte_len(u32 str, s16 max)
{
    {
        s32 count;
        u32 len;
        u8 c;
        count = 0;
        if (pp_ld_u8(str) == 255)
            {
                len = 1;
                do
                    {
                        len = len + 2;
                        count++;
                        if (pp_ld_u8(str + (len - 1) * 1u) == 0 && pp_ld_u8(str + (len - 2) * 1u) == 0)
                            {
                                break;
                            }
                    }
                while (max < 0 || count <= max);
            }
        else
            {
                len = 0;
                do
                    {
                        c = pp_ld_u8(str);
                        len++;
                        count++;
                        str++;
                        if (c == 0)
                            {
                                break;
                            }
                    }
                while (max < 0 || count <= max);
            }
        return (s32)len;
    }
}

PPRet pp_thunk_text_byte_len(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_text_byte_len(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_text_byte_len = { "text_byte_len", 0x800B66B0u, "ii", 'i', 32, pp_thunk_text_byte_len, 'g' };
