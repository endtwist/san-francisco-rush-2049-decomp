/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AED18
 *   ROM addr : 0x800AED18   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/func_800AED18.c (byte-matched; lock src/blob/func_800AED18.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AED18.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800AED18(void);

/* func_800AED18 @ 0x800AED18: mechanically ported by port.py */
void pp_func_800AED18(void)
{
    {
    }
}

PPRet pp_thunk_func_800AED18(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800AED18();
    return r;
}
const PPPortInfo pp_info_func_800AED18 = { "func_800AED18", 0x800AED18u, "", 'v', 32, pp_thunk_func_800AED18, 'g' };
