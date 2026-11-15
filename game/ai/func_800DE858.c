/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DE858
 *   ROM addr : 0x800DE858   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DE858.c (byte-matched; lock src/blob/func_800DE858.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DE858.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800DE858(void);

/* func_800DE858 @ 0x800DE858: mechanically ported by port.py */
void pp_func_800DE858(void)
{
    {
    }
}

PPRet pp_thunk_func_800DE858(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DE858();
    return r;
}
const PPPortInfo pp_info_func_800DE858 = { "func_800DE858", 0x800DE858u, "", 'v', 32, pp_thunk_func_800DE858, 'g' };
