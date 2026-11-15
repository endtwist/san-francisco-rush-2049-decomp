/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008B424
 *   ROM addr : 0x8008B424   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_8008B424.c (byte-matched; lock src/blob/func_8008B424.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008B424.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_8008B424(u32 v);

/* func_8008B424 @ 0x8008B424: mechanically ported by port.py */
f32 pp_func_8008B424(u32 v)
{
    {
        f32 sum = (f32)((((pp_ld_f32((v + (u32)(0) * 4u)) * pp_ld_f32((v + (u32)(0) * 4u))) + (pp_ld_f32((v + (u32)(1) * 4u)) * pp_ld_f32((v + (u32)(1) * 4u)))) + (pp_ld_f32((v + (u32)(2) * 4u)) * pp_ld_f32((v + (u32)(2) * 4u)))));
        if ((sum < pp_ld_f32(0x80123888u)))
            (sum = (f32)(pp_ld_f32(0x80123888u)));
        return (0x1.0000000000000p+0f / sqrtf(sum));
    }
}

PPRet pp_thunk_func_8008B424(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_8008B424((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008B424 = { "func_8008B424", 0x8008B424u, "i", 'f', 32, pp_thunk_func_8008B424, 'g' };
