/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009EBB8
 *   ROM addr : 0x8009EBB8   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8009EBB8.c (byte-matched; lock src/blob/func_8009EBB8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009EBB8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8009EBB8(void);

/* func_8009EBB8 @ 0x8009EBB8: mechanically ported by port.py */
void pp_func_8009EBB8(void)
{
    {
    }
}

PPRet pp_thunk_func_8009EBB8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8009EBB8();
    return r;
}
const PPPortInfo pp_info_func_8009EBB8 = { "func_8009EBB8", 0x8009EBB8u, "", 'v', 32, pp_thunk_func_8009EBB8, 'g' };
