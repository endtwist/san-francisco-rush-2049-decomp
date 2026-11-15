/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DABCC
 *   ROM addr : 0x800DABCC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DABCC.c (byte-matched; lock src/blob/func_800DABCC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DABCC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800DABCC(void);

/* func_800DABCC @ 0x800DABCC: mechanically ported by port.py */
void pp_func_800DABCC(void)
{
    {
    }
}

PPRet pp_thunk_func_800DABCC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DABCC();
    return r;
}
const PPPortInfo pp_info_func_800DABCC = { "func_800DABCC", 0x800DABCCu, "", 'v', 32, pp_thunk_func_800DABCC, 'g' };
