/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80087804
 *   ROM addr : 0x80087804   size: 220 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/func_80087804.c (byte-matched; lock src/blob/func_80087804.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80087804.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_80087804(s32 arg0);

/* func_80087804 @ 0x80087804: mechanically ported by port.py */
s32 pp_func_80087804(s32 arg0)
{
    {
        if ((arg0 < 0))
            {
                (arg0 = (s32)((-arg0)));
            }
        if ((arg0 >= 513))
            {
                return 10;
            }
        if ((arg0 >= 257))
            {
                return 9;
            }
        if ((arg0 >= 129))
            {
                return 8;
            }
        if ((arg0 >= 65))
            {
                return 7;
            }
        if ((arg0 >= 33))
            {
                return 6;
            }
        if ((arg0 >= 17))
            {
                return 5;
            }
        if ((arg0 >= 9))
            {
                return 4;
            }
        if ((arg0 >= 5))
            {
                return 3;
            }
        if ((arg0 >= 3))
            {
                return 2;
            }
        if ((arg0 >= 2))
            {
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_func_80087804(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80087804((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80087804 = { "func_80087804", 0x80087804u, "i", 'i', 32, pp_thunk_func_80087804, 'g' };
