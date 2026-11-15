/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E2CC0
 *   ROM addr : 0x800E2CC0   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E2CC0.c (byte-matched; lock src/blob/func_800E2CC0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E2CC0.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_800E2CC0(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

/* func_800E2CC0 @ 0x800E2CC0: mechanically ported by port.py */
s16 pp_func_800E2CC0(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    {
        return ((s16)((((pp_div_s32(((s32)(((((arg1 - arg0)) * arg2)))), arg3)) + arg0))));
    }
}

PPRet pp_thunk_func_800E2CC0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800E2CC0((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E2CC0 = { "func_800E2CC0", 0x800E2CC0u, "iiii", 'i', 16, pp_thunk_func_800E2CC0, 'g' };
