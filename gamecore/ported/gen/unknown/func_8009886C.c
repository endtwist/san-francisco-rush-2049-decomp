/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009886C
 *   ROM addr : 0x8009886C   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8009886C.c (byte-matched; lock src/blob/func_8009886C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009886C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8009886C(void);

/* func_8009886C @ 0x8009886C: mechanically ported by port.py */
void pp_func_8009886C(void)
{
    {
    }
}

PPRet pp_thunk_func_8009886C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8009886C();
    return r;
}
const PPPortInfo pp_info_func_8009886C = { "func_8009886C", 0x8009886Cu, "", 'v', 32, pp_thunk_func_8009886C, 'g' };
