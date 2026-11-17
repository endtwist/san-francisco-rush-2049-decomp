/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : text_char_count
 *   ROM addr : 0x800BE744   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BE744.c (byte-matched; lock src/blob/func_800BE744.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/text_char_count.c (see docs/058). */
#include "pp_rt.h"

s32 pp_text_char_count(u32 string);

/* text_char_count @ 0x800BE744: mechanically ported by port.py */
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
