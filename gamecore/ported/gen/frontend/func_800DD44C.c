/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DD44C
 *   ROM addr : 0x800DD44C   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800DD44C.c (byte-matched; lock src/blob/func_800DD44C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DD44C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800DD44C(void);

/* func_800DD44C @ 0x800DD44C: mechanically ported by port.py */
void pp_func_800DD44C(void)
{
    {
    }
}

PPRet pp_thunk_func_800DD44C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DD44C();
    return r;
}
const PPPortInfo pp_info_func_800DD44C = { "func_800DD44C", 0x800DD44Cu, "", 'v', 32, pp_thunk_func_800DD44C, 'g' };
