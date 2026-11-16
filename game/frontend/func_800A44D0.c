/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A44D0
 *   ROM addr : 0x800A44D0   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A44D0.c (byte-matched; lock src/blob/func_800A44D0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A44D0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A44D0(s32 arg0);

/* func_800A44D0 @ 0x800A44D0: mechanically ported by port.py */
void pp_func_800A44D0(s32 arg0)
{
    {
        pp_st_s32(0x80144008u, arg0);
    }
}

PPRet pp_thunk_func_800A44D0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A44D0((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A44D0 = { "func_800A44D0", 0x800A44D0u, "i", 'v', 32, pp_thunk_func_800A44D0, 'g' };
