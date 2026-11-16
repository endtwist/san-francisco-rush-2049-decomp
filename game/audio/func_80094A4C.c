/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80094A4C
 *   ROM addr : 0x80094A4C   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80094A4C.c (byte-matched; lock src/blob/func_80094A4C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80094A4C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80094A4C(void);

/* func_80094A4C @ 0x80094A4C: mechanically ported by port.py */
void pp_func_80094A4C(void)
{
    {
    }
}

PPRet pp_thunk_func_80094A4C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80094A4C();
    return r;
}
const PPPortInfo pp_info_func_80094A4C = { "func_80094A4C", 0x80094A4Cu, "", 'v', 32, pp_thunk_func_80094A4C, 'g' };
