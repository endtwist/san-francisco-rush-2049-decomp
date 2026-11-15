/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FE790
 *   ROM addr : 0x800FE790   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800FE790.c (byte-matched; lock src/blob/func_800FE790.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FE790.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800FE790(s32 arg0, s32 arg1);

/* func_800FE790 @ 0x800FE790: mechanically ported by port.py */
void pp_func_800FE790(s32 arg0, s32 arg1)
{
    {
    }
}

PPRet pp_thunk_func_800FE790(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800FE790((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800FE790 = { "func_800FE790", 0x800FE790u, "ii", 'v', 32, pp_thunk_func_800FE790, 'g' };
