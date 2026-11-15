/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008E098
 *   ROM addr : 0x8008E098   size: 32 bytes   image: game (0x80086A50)
 *   subsystem: math
 *   source   : SFRush2049-decomp/src/blob/groups/dot_vector_length/group.c (byte-matched; lock src/blob/groups/dot_vector_length/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008E098.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_8008E098(f32 x, f32 y, f32 z);

/* func_8008E098 @ 0x8008E098: mechanically ported by port.py */
f32 pp_func_8008E098(f32 x, f32 y, f32 z)
{
    {
        return sqrtf(((((x * x) + (y * y))) + (z * z)));
    }
}

PPRet pp_thunk_func_8008E098(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_8008E098((f32)a[0].v.f, (f32)a[1].v.f, (f32)a[2].v.f);
    return r;
}
const PPPortInfo pp_info_func_8008E098 = { "func_8008E098", 0x8008E098u, "fff", 'f', 32, pp_thunk_func_8008E098, 'g' };
