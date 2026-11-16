/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CD0FC
 *   ROM addr : 0x800CD0FC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800CD0FC.c (byte-matched; lock src/blob/func_800CD0FC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CD0FC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800CD0FC(void);

/* func_800CD0FC @ 0x800CD0FC: mechanically ported by port.py */
void pp_func_800CD0FC(void)
{
    {
    }
}

PPRet pp_thunk_func_800CD0FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CD0FC();
    return r;
}
const PPPortInfo pp_info_func_800CD0FC = { "func_800CD0FC", 0x800CD0FCu, "", 'v', 32, pp_thunk_func_800CD0FC, 'g' };
