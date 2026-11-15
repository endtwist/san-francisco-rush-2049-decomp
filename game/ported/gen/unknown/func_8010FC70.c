/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010FC70
 *   ROM addr : 0x8010FC70   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010FC70.c (byte-matched; lock src/blob/func_8010FC70.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010FC70.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8010FC70(s32 arg0);

/* func_8010FC70 @ 0x8010FC70: mechanically ported by port.py */
void pp_func_8010FC70(s32 arg0)
{
    {
        pp_st_s32(0x8011EAA8u, 0);
    }
}

PPRet pp_thunk_func_8010FC70(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010FC70((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010FC70 = { "func_8010FC70", 0x8010FC70u, "i", 'v', 32, pp_thunk_func_8010FC70, 'g' };
