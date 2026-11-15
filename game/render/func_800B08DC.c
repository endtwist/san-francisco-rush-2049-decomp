/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B08DC
 *   ROM addr : 0x800B08DC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B08DC.c (byte-matched; lock src/blob/func_800B08DC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B08DC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B08DC(void);

/* func_800B08DC @ 0x800B08DC: mechanically ported by port.py */
void pp_func_800B08DC(void)
{
    {
    }
}

PPRet pp_thunk_func_800B08DC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B08DC();
    return r;
}
const PPPortInfo pp_info_func_800B08DC = { "func_800B08DC", 0x800B08DCu, "", 'v', 32, pp_thunk_func_800B08DC, 'g' };
