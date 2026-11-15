/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009591C
 *   ROM addr : 0x8009591C   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_8009591C.c (byte-matched; lock src/blob/func_8009591C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009591C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8009591C(void);

/* func_8009591C @ 0x8009591C: mechanically ported by port.py */
void pp_func_8009591C(void)
{
    {
    }
}

PPRet pp_thunk_func_8009591C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8009591C();
    return r;
}
const PPPortInfo pp_info_func_8009591C = { "func_8009591C", 0x8009591Cu, "", 'v', 32, pp_thunk_func_8009591C, 'g' };
