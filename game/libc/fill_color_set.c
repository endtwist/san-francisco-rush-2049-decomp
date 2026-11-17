/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : fill_color_set
 *   ROM addr : 0x800A5560   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A5560.c (byte-matched; lock src/blob/func_800A5560.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/libc/fill_color_set.c (see docs/058). */
#include "pp_rt.h"

void pp_fill_color_set(u16 color);

/* fill_color_set @ 0x800A5560: mechanically ported by port.py */
void pp_fill_color_set(u16 color)
{
    {
        pp_st_u32(0x80124FC8u, (u32)((color << 16) | color));
    }
}

PPRet pp_thunk_fill_color_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_fill_color_set((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_fill_color_set = { "fill_color_set", 0x800A5560u, "i", 'v', 32, pp_thunk_fill_color_set, 'g' };
