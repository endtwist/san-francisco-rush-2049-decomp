/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DA0B4
 *   ROM addr : 0x800DA0B4   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DA0B4.c (byte-matched; lock src/blob/func_800DA0B4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DA0B4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800DA0B4(void);

/* func_800DA0B4 @ 0x800DA0B4: mechanically ported by port.py */
void pp_func_800DA0B4(void)
{
    {
    }
}

PPRet pp_thunk_func_800DA0B4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DA0B4();
    return r;
}
const PPPortInfo pp_info_func_800DA0B4 = { "func_800DA0B4", 0x800DA0B4u, "", 'v', 32, pp_thunk_func_800DA0B4, 'g' };
