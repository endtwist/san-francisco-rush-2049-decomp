/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F1928
 *   ROM addr : 0x800F1928   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F1928.c (byte-matched; lock src/blob/func_800F1928.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F1928.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F1928(void);

/* func_800F1928 @ 0x800F1928: mechanically ported by port.py */
void pp_func_800F1928(void)
{
    {
    }
}

PPRet pp_thunk_func_800F1928(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F1928();
    return r;
}
const PPPortInfo pp_info_func_800F1928 = { "func_800F1928", 0x800F1928u, "", 'v', 32, pp_thunk_func_800F1928, 'g' };
