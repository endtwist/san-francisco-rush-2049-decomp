/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008A6A4
 *   ROM addr : 0x8008A6A4   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008A6A4.c (byte-matched; lock src/blob/func_8008A6A4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008A6A4.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8008A6A4(s32 arg0);

/* func_8008A6A4 @ 0x8008A6A4: mechanically ported by port.py */
s32 pp_func_8008A6A4(s32 arg0)
{
    {
        return (((s32)(pp_ld_s8((((u32)(0x80144031u) + (u32)(((arg0 * 772))) * 1u))))) == 0);
    }
}

PPRet pp_thunk_func_8008A6A4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008A6A4((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008A6A4 = { "func_8008A6A4", 0x8008A6A4u, "i", 'i', 32, pp_thunk_func_8008A6A4, 'g' };
