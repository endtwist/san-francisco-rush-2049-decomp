/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DC994
 *   ROM addr : 0x800DC994   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800DC994.c (byte-matched; lock src/blob/func_800DC994.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DC994.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800DC994(void);

/* func_800DC994 @ 0x800DC994: mechanically ported by port.py */
void pp_func_800DC994(void)
{
    {
    }
}

PPRet pp_thunk_func_800DC994(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DC994();
    return r;
}
const PPPortInfo pp_info_func_800DC994 = { "func_800DC994", 0x800DC994u, "", 'v', 32, pp_thunk_func_800DC994, 'g' };
