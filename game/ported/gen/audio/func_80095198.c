/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80095198
 *   ROM addr : 0x80095198   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80095198.c (byte-matched; lock src/blob/func_80095198.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80095198.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_80095198(f32 x, f32 delta);

/* func_80095198 @ 0x80095198: mechanically ported by port.py */
s32 pp_func_80095198(f32 x, f32 delta)
{
    {
        f32 sum = (f32)((x + delta));
        if ((pp_ld_f32(0x80152748u) < x))
            (sum = (f32)((f32)sum - (f32)(0x1.c200000000000p+13f)));
        return (sum < pp_ld_f32(0x80152748u));
    }
}

PPRet pp_thunk_func_80095198(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80095198((f32)a[0].v.f, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_func_80095198 = { "func_80095198", 0x80095198u, "ff", 'i', 32, pp_thunk_func_80095198, 'g' };
