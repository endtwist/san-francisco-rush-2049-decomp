/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008B3C8
 *   ROM addr : 0x8008B3C8   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_8008B3C8.c (byte-matched; lock src/blob/func_8008B3C8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008B3C8.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_8008B3C8(u32 v);

/* func_8008B3C8 @ 0x8008B3C8: mechanically ported by port.py */
f32 pp_func_8008B3C8(u32 v)
{
    {
        return sqrtf((((pp_ld_f32((v + (u32)(0) * 4u)) * pp_ld_f32((v + (u32)(0) * 4u))) + (pp_ld_f32((v + (u32)(1) * 4u)) * pp_ld_f32((v + (u32)(1) * 4u)))) + (pp_ld_f32((v + (u32)(2) * 4u)) * pp_ld_f32((v + (u32)(2) * 4u)))));
    }
}

PPRet pp_thunk_func_8008B3C8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_8008B3C8((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008B3C8 = { "func_8008B3C8", 0x8008B3C8u, "i", 'f', 32, pp_thunk_func_8008B3C8, 'g' };
