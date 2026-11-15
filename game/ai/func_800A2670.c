/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A2670
 *   ROM addr : 0x800A2670   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_800A2670.c (byte-matched; lock src/blob/func_800A2670.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A2670.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A2670(void);

/* func_800A2670 @ 0x800A2670: mechanically ported by port.py */
void pp_func_800A2670(void)
{
    {
    }
}

PPRet pp_thunk_func_800A2670(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A2670();
    return r;
}
const PPPortInfo pp_info_func_800A2670 = { "func_800A2670", 0x800A2670u, "", 'v', 32, pp_thunk_func_800A2670, 'g' };
