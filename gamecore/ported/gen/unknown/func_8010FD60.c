/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010FD60
 *   ROM addr : 0x8010FD60   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010FD60.c (byte-matched; lock src/blob/func_8010FD60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010FD60.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8010FD60(s32 arg0);

/* func_8010FD60 @ 0x8010FD60: mechanically ported by port.py */
s32 pp_func_8010FD60(s32 arg0)
{
    {
        return ((s32)((((u32)(((arg0 & 268435455)))) | 2952790016u)));
    }
}

PPRet pp_thunk_func_8010FD60(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8010FD60((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010FD60 = { "func_8010FD60", 0x8010FD60u, "i", 'i', 32, pp_thunk_func_8010FD60, 'g' };
