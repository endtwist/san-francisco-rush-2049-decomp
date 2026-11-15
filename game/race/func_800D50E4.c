/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D50E4
 *   ROM addr : 0x800D50E4   size: 40 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800D50E4.c (byte-matched; lock src/blob/func_800D50E4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D50E4.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800D50E4(u32 seed);

/* func_800D50E4 @ 0x800D50E4: mechanically ported by port.py */
s32 pp_func_800D50E4(u32 seed)
{
    {
        pp_st_u32(seed, ((pp_ld_u32(seed) * ((u32)(1103515245))) + ((u32)(12345))));
        return ((s32)((((pp_ld_u32(seed) >> 16)) & ((u32)(32767)))));
    }
}

PPRet pp_thunk_func_800D50E4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800D50E4((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D50E4 = { "func_800D50E4", 0x800D50E4u, "i", 'i', 32, pp_thunk_func_800D50E4, 'g' };
