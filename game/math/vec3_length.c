/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vec3_length
 *   ROM addr : 0x8008B3C8   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_8008B3C8.c (byte-matched; lock src/blob/func_8008B3C8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/vec3_length.c (see docs/058). */
#include "pp_rt.h"

f32 pp_vec3_length(u32 v);

/* vec3_length @ 0x8008B3C8: mechanically ported by port.py */
f32 pp_vec3_length(u32 v)
{
    {
        return sqrtf((pp_ld_f32(v + 0 * 4u) * pp_ld_f32(v + 0 * 4u) + pp_ld_f32(v + 1 * 4u) * pp_ld_f32(v + 1 * 4u)) + pp_ld_f32(v + 2 * 4u) * pp_ld_f32(v + 2 * 4u));
    }
}

PPRet pp_thunk_vec3_length(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_vec3_length(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vec3_length = { "vec3_length", 0x8008B3C8u, "i", 'f', 32, pp_thunk_vec3_length, 'g' };
