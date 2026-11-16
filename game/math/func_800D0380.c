/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D0380
 *   ROM addr : 0x800D0380   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D0380.c (byte-matched; lock src/blob/func_800D0380.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D0380.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D0380(s16 arg0);

/* func_800D0380 @ 0x800D0380: mechanically ported by port.py */
void pp_func_800D0380(s16 arg0)
{
    {
        pp_st_s16((((u32)((((u32)(((u32)(0x8014A96Cu))) + (u32)(((((s32)(arg0)) * 2056))) * 1u))))), ((s16)(1)));
    }
}

PPRet pp_thunk_func_800D0380(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D0380((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D0380 = { "func_800D0380", 0x800D0380u, "i", 'v', 32, pp_thunk_func_800D0380, 'g' };
