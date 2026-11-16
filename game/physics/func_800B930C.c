/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B930C
 *   ROM addr : 0x800B930C   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800B930C.c (byte-matched; lock src/blob/func_800B930C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B930C.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800B930C(s32 index);

/* func_800B930C @ 0x800B930C: mechanically ported by port.py */
s32 pp_func_800B930C(s32 index)
{
    {
        if (((index + 1) == ((s32)(pp_ld_s16((0x80151CE8u + 8 /*.count*/))))))
            return ((s32)(pp_ld_s16((0x80151CE8u + 2 /*.first*/))));
        return (index + 1);
    }
}

PPRet pp_thunk_func_800B930C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800B930C((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B930C = { "func_800B930C", 0x800B930Cu, "i", 'i', 32, pp_thunk_func_800B930C, 'g' };
