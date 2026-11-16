/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A48BC
 *   ROM addr : 0x800A48BC   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A48BC.c (byte-matched; lock src/blob/func_800A48BC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A48BC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A48BC(void);

/* func_800A48BC @ 0x800A48BC: mechanically ported by port.py */
void pp_func_800A48BC(void)
{
    {
        pp_st_s32(0x8012E6D0u, 0);
    }
}

PPRet pp_thunk_func_800A48BC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A48BC();
    return r;
}
const PPPortInfo pp_info_func_800A48BC = { "func_800A48BC", 0x800A48BCu, "", 'v', 32, pp_thunk_func_800A48BC, 'g' };
