/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AA44C
 *   ROM addr : 0x800AA44C   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800AA44C.c (byte-matched; lock src/blob/func_800AA44C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AA44C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800AA44C(void);

/* func_800AA44C @ 0x800AA44C: mechanically ported by port.py */
void pp_func_800AA44C(void)
{
    {
    }
}

PPRet pp_thunk_func_800AA44C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800AA44C();
    return r;
}
const PPPortInfo pp_info_func_800AA44C = { "func_800AA44C", 0x800AA44Cu, "", 'v', 32, pp_thunk_func_800AA44C, 'g' };
