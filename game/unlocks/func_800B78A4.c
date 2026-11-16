/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B78A4
 *   ROM addr : 0x800B78A4   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B78A4.c (byte-matched; lock src/blob/func_800B78A4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B78A4.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800B78A4(u32 x, u8 n);

/* func_800B78A4 @ 0x800B78A4: mechanically ported by port.py */
s32 pp_func_800B78A4(u32 x, u8 n)
{
    {
        s32 c = (s32)(0);
        while (((((s32)(n)) != 0) && (x != ((u32)(0)))))
            {
                if ((x & ((u32)(1))))
                    {
                        (c++);
                    }
                (n--);
                (x = (u32)((u32)x >> (1)));
            }
        return c;
    }
}

PPRet pp_thunk_func_800B78A4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800B78A4((u32)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B78A4 = { "func_800B78A4", 0x800B78A4u, "ii", 'i', 32, pp_thunk_func_800B78A4, 'g' };
