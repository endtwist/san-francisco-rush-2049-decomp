/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008AE2C
 *   ROM addr : 0x8008AE2C   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008AE2C.c (byte-matched; lock src/blob/func_8008AE2C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008AE2C.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_8008AE2C(s32 arg0);

/* func_8008AE2C @ 0x8008AE2C: mechanically ported by port.py */
s16 pp_func_8008AE2C(s32 arg0)
{
    {
        return pp_ld_s16(((u32)((((u32)(((u32)((((((u32)(((arg0 * 68)))) + 2148728832u)))))) + (u32)(((-6378))) * 1u)))));
    }
}

PPRet pp_thunk_func_8008AE2C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008AE2C((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008AE2C = { "func_8008AE2C", 0x8008AE2Cu, "i", 'i', 16, pp_thunk_func_8008AE2C, 'g' };
