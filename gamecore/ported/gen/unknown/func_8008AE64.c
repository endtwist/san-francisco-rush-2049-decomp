/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008AE64
 *   ROM addr : 0x8008AE64   size: 40 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008AE64.c (byte-matched; lock src/blob/func_8008AE64.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008AE64.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8008AE64(s16 arg0);

/* func_8008AE64 @ 0x8008AE64: mechanically ported by port.py */
s32 pp_func_8008AE64(s16 arg0)
{
    {
        return pp_ld_s32((((u32)((((u32)(((u32)(0x8012E700u))) + (u32)(((((s32)(arg0)) * 68))) * 1u))))));
    }
}

PPRet pp_thunk_func_8008AE64(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008AE64((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008AE64 = { "func_8008AE64", 0x8008AE64u, "i", 'i', 32, pp_thunk_func_8008AE64, 'g' };
