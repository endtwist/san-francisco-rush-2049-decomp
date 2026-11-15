/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800972BC
 *   ROM addr : 0x800972BC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800972BC.c (byte-matched; lock src/blob/func_800972BC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800972BC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800972BC(void);

/* func_800972BC @ 0x800972BC: mechanically ported by port.py */
void pp_func_800972BC(void)
{
    {
    }
}

PPRet pp_thunk_func_800972BC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800972BC();
    return r;
}
const PPPortInfo pp_info_func_800972BC = { "func_800972BC", 0x800972BCu, "", 'v', 32, pp_thunk_func_800972BC, 'g' };
