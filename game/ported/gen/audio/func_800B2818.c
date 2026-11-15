/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B2818
 *   ROM addr : 0x800B2818   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B2818.c (byte-matched; lock src/blob/func_800B2818.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B2818.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B2818(void);

/* func_800B2818 @ 0x800B2818: mechanically ported by port.py */
void pp_func_800B2818(void)
{
    {
    }
}

PPRet pp_thunk_func_800B2818(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B2818();
    return r;
}
const PPPortInfo pp_info_func_800B2818 = { "func_800B2818", 0x800B2818u, "", 'v', 32, pp_thunk_func_800B2818, 'g' };
