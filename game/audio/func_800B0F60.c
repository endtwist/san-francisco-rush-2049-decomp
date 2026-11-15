/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B0F60
 *   ROM addr : 0x800B0F60   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B0F60.c (byte-matched; lock src/blob/func_800B0F60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B0F60.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B0F60(void);

/* func_800B0F60 @ 0x800B0F60: mechanically ported by port.py */
void pp_func_800B0F60(void)
{
    {
    }
}

PPRet pp_thunk_func_800B0F60(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B0F60();
    return r;
}
const PPPortInfo pp_info_func_800B0F60 = { "func_800B0F60", 0x800B0F60u, "", 'v', 32, pp_thunk_func_800B0F60, 'g' };
