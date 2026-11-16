/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008A6FC
 *   ROM addr : 0x8008A6FC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008A6FC.c (byte-matched; lock src/blob/func_8008A6FC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008A6FC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008A6FC(void);

/* func_8008A6FC @ 0x8008A6FC: mechanically ported by port.py */
void pp_func_8008A6FC(void)
{
    {
    }
}

PPRet pp_thunk_func_8008A6FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008A6FC();
    return r;
}
const PPPortInfo pp_info_func_8008A6FC = { "func_8008A6FC", 0x8008A6FCu, "", 'v', 32, pp_thunk_func_8008A6FC, 'g' };
