/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AF064
 *   ROM addr : 0x800AF064   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800AF064.c (byte-matched; lock src/blob/func_800AF064.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AF064.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800AF064(void);

/* func_800AF064 @ 0x800AF064: mechanically ported by port.py */
void pp_func_800AF064(void)
{
    {
    }
}

PPRet pp_thunk_func_800AF064(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800AF064();
    return r;
}
const PPPortInfo pp_info_func_800AF064 = { "func_800AF064", 0x800AF064u, "", 'v', 32, pp_thunk_func_800AF064, 'g' };
