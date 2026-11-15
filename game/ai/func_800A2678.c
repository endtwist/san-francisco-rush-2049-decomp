/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A2678
 *   ROM addr : 0x800A2678   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_800A2678.c (byte-matched; lock src/blob/func_800A2678.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A2678.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A2678(void);

/* func_800A2678 @ 0x800A2678: mechanically ported by port.py */
void pp_func_800A2678(void)
{
    {
    }
}

PPRet pp_thunk_func_800A2678(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A2678();
    return r;
}
const PPPortInfo pp_info_func_800A2678 = { "func_800A2678", 0x800A2678u, "", 'v', 32, pp_thunk_func_800A2678, 'g' };
