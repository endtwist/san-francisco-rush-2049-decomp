/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A78B0
 *   ROM addr : 0x800A78B0   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A78B0.c (byte-matched; lock src/blob/func_800A78B0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A78B0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A78B0(u32 arg0, s16 arg1);

/* func_800A78B0 @ 0x800A78B0: mechanically ported by port.py */
void pp_func_800A78B0(u32 arg0, s16 arg1)
{
    {
        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((6)) * 1u)))), arg1);
    }
}

PPRet pp_thunk_func_800A78B0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A78B0((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A78B0 = { "func_800A78B0", 0x800A78B0u, "ii", 'v', 32, pp_thunk_func_800A78B0, 'g' };
