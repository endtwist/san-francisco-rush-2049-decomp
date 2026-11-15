/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010FC60
 *   ROM addr : 0x8010FC60   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010FC60.c (byte-matched; lock src/blob/func_8010FC60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010FC60.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8010FC60(s32 arg0);

/* func_8010FC60 @ 0x8010FC60: mechanically ported by port.py */
s32 pp_func_8010FC60(s32 arg0)
{
    {
        pp_st_s32(0x8011EAA8u, arg0);
        return 0;
    }
}

PPRet pp_thunk_func_8010FC60(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8010FC60((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010FC60 = { "func_8010FC60", 0x8010FC60u, "i", 'i', 32, pp_thunk_func_8010FC60, 'g' };
