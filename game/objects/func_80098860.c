/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80098860
 *   ROM addr : 0x80098860   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80098860.c (byte-matched; lock src/blob/func_80098860.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80098860.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80098860(u32 arg0);

/* func_80098860 @ 0x80098860: mechanically ported by port.py */
void pp_func_80098860(u32 arg0)
{
    {
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u)))), 0);
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), 0);
    }
}

PPRet pp_thunk_func_80098860(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80098860((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80098860 = { "func_80098860", 0x80098860u, "i", 'v', 32, pp_thunk_func_80098860, 'g' };
