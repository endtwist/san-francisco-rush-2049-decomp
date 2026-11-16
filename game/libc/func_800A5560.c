/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A5560
 *   ROM addr : 0x800A5560   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A5560.c (byte-matched; lock src/blob/func_800A5560.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A5560.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A5560(u16 color);

/* func_800A5560 @ 0x800A5560: mechanically ported by port.py */
void pp_func_800A5560(u16 color)
{
    {
        pp_st_u32(0x80124FC8u, ((u32)((((((s32)(color)) << 16)) | ((s32)(color))))));
    }
}

PPRet pp_thunk_func_800A5560(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A5560((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A5560 = { "func_800A5560", 0x800A5560u, "i", 'v', 32, pp_thunk_func_800A5560, 'g' };
