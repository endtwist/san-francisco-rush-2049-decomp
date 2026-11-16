/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80097ACC
 *   ROM addr : 0x80097ACC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80097ACC.c (byte-matched; lock src/blob/func_80097ACC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80097ACC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80097ACC(void);

/* func_80097ACC @ 0x80097ACC: mechanically ported by port.py */
void pp_func_80097ACC(void)
{
    {
    }
}

PPRet pp_thunk_func_80097ACC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80097ACC();
    return r;
}
const PPPortInfo pp_info_func_80097ACC = { "func_80097ACC", 0x80097ACCu, "", 'v', 32, pp_thunk_func_80097ACC, 'g' };
