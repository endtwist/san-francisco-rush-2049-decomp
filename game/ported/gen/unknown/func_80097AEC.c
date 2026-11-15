/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80097AEC
 *   ROM addr : 0x80097AEC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80097AEC.c (byte-matched; lock src/blob/func_80097AEC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80097AEC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80097AEC(void);

/* func_80097AEC @ 0x80097AEC: mechanically ported by port.py */
void pp_func_80097AEC(void)
{
    {
    }
}

PPRet pp_thunk_func_80097AEC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80097AEC();
    return r;
}
const PPPortInfo pp_info_func_80097AEC = { "func_80097AEC", 0x80097AECu, "", 'v', 32, pp_thunk_func_80097AEC, 'g' };
