/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FE79C
 *   ROM addr : 0x800FE79C   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800FE79C.c (byte-matched; lock src/blob/func_800FE79C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FE79C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800FE79C(void);

/* func_800FE79C @ 0x800FE79C: mechanically ported by port.py */
void pp_func_800FE79C(void)
{
    {
    }
}

PPRet pp_thunk_func_800FE79C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800FE79C();
    return r;
}
const PPPortInfo pp_info_func_800FE79C = { "func_800FE79C", 0x800FE79Cu, "", 'v', 32, pp_thunk_func_800FE79C, 'g' };
