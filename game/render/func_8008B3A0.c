/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008B3A0
 *   ROM addr : 0x8008B3A0   size: 40 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008B3A0.c (byte-matched; lock src/blob/func_8008B3A0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008B3A0.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8008B3A0(s16 arg0);

/* func_8008B3A0 @ 0x8008B3A0: mechanically ported by port.py */
s32 pp_func_8008B3A0(s16 arg0)
{
    {
        return pp_ld_s32((((u32)((((u32)(((u32)(0x8012E708u))) + (u32)(((((s32)(arg0)) * 68))) * 1u))))));
    }
}

PPRet pp_thunk_func_8008B3A0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008B3A0((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008B3A0 = { "func_8008B3A0", 0x8008B3A0u, "i", 'i', 32, pp_thunk_func_8008B3A0, 'g' };
