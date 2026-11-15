/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A3518
 *   ROM addr : 0x800A3518   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A3518.c (byte-matched; lock src/blob/func_800A3518.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A3518.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800A3518(s32 i);

/* func_800A3518 @ 0x800A3518: mechanically ported by port.py */
s32 pp_func_800A3518(s32 i)
{
    {
        s32 n = (s32)(0);
        s32 k;
        u32 c = (u32)(((u32)((0x80144030u + (u32)(i) * 772u))));
        for ((k = (s32)(0)); (k < 16); (k++))
            {
                if ((pp_ld_s32((((c + 140 /*.e*/) + (u32)(k) * 40u) + 0 /*.v*/)) == 0))
                    {
                        (n++);
                    }
            }
        return n;
    }
}

PPRet pp_thunk_func_800A3518(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800A3518((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A3518 = { "func_800A3518", 0x800A3518u, "i", 'i', 32, pp_thunk_func_800A3518, 'g' };
