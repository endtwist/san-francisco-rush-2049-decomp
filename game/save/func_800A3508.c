/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A3508
 *   ROM addr : 0x800A3508   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A3508.c (byte-matched; lock src/blob/func_800A3508.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A3508.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800A3508(s32 arg0);

/* func_800A3508 @ 0x800A3508: mechanically ported by port.py */
s32 pp_func_800A3508(s32 arg0)
{
    {
        return (((s32)(((arg0 + 255)))) >> 8);
    }
}

PPRet pp_thunk_func_800A3508(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800A3508((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A3508 = { "func_800A3508", 0x800A3508u, "i", 'i', 32, pp_thunk_func_800A3508, 'g' };
