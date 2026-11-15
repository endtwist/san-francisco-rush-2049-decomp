/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009D444
 *   ROM addr : 0x8009D444   size: 24 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_8009D444.c (byte-matched; lock src/blob/func_8009D444.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009D444.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_8009D444(f32 x, f32 y);

/* func_8009D444 @ 0x8009D444: mechanically ported by port.py */
f32 pp_func_8009D444(f32 x, f32 y)
{
    {
        return sqrtf(((x * x) + (y * y)));
    }
}

PPRet pp_thunk_func_8009D444(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_8009D444((f32)a[0].v.f, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_func_8009D444 = { "func_8009D444", 0x8009D444u, "ff", 'f', 32, pp_thunk_func_8009D444, 'g' };
