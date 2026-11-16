/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80091BFC
 *   ROM addr : 0x80091BFC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80091BFC.c (byte-matched; lock src/blob/func_80091BFC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80091BFC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80091BFC(void);

/* func_80091BFC @ 0x80091BFC: mechanically ported by port.py */
void pp_func_80091BFC(void)
{
    {
    }
}

PPRet pp_thunk_func_80091BFC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80091BFC();
    return r;
}
const PPPortInfo pp_info_func_80091BFC = { "func_80091BFC", 0x80091BFCu, "", 'v', 32, pp_thunk_func_80091BFC, 'g' };
