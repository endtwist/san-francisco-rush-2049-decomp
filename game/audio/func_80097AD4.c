/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80097AD4
 *   ROM addr : 0x80097AD4   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80097AD4.c (byte-matched; lock src/blob/func_80097AD4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80097AD4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80097AD4(void);

/* func_80097AD4 @ 0x80097AD4: mechanically ported by port.py */
void pp_func_80097AD4(void)
{
    {
    }
}

PPRet pp_thunk_func_80097AD4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80097AD4();
    return r;
}
const PPPortInfo pp_info_func_80097AD4 = { "func_80097AD4", 0x80097AD4u, "", 'v', 32, pp_thunk_func_80097AD4, 'g' };
