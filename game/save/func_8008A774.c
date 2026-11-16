/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008A774
 *   ROM addr : 0x8008A774   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008A774.c (byte-matched; lock src/blob/func_8008A774.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008A774.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008A774(void);

/* func_8008A774 @ 0x8008A774: mechanically ported by port.py */
void pp_func_8008A774(void)
{
    {
    }
}

PPRet pp_thunk_func_8008A774(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008A774();
    return r;
}
const PPPortInfo pp_info_func_8008A774 = { "func_8008A774", 0x8008A774u, "", 'v', 32, pp_thunk_func_8008A774, 'g' };
