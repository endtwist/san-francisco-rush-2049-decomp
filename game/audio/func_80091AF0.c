/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80091AF0
 *   ROM addr : 0x80091AF0   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80091AF0.c (byte-matched; lock src/blob/func_80091AF0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80091AF0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80091AF0(void);

/* func_80091AF0 @ 0x80091AF0: mechanically ported by port.py */
void pp_func_80091AF0(void)
{
    {
    }
}

PPRet pp_thunk_func_80091AF0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80091AF0();
    return r;
}
const PPPortInfo pp_info_func_80091AF0 = { "func_80091AF0", 0x80091AF0u, "", 'v', 32, pp_thunk_func_80091AF0, 'g' };
