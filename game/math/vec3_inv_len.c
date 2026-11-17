/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vec3_inv_len
 *   ROM addr : 0x8008B424   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_8008B424.c (byte-matched; lock src/blob/func_8008B424.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/vec3_inv_len.c (see docs/058). */
#include "pp_rt.h"

f32 pp_vec3_inv_len(u32 v);

/* vec3_inv_len @ 0x8008B424: mechanically ported by port.py */
f32 pp_vec3_inv_len(u32 v)
{
    {
        f32 sum = (pp_ld_f32(v + 0 * 4u) * pp_ld_f32(v + 0 * 4u) + pp_ld_f32(v + 1 * 4u) * pp_ld_f32(v + 1 * 4u)) + pp_ld_f32(v + 2 * 4u) * pp_ld_f32(v + 2 * 4u);
        if (sum < pp_ld_f32(0x80123888u))
            sum = pp_ld_f32(0x80123888u);
        return 1.0f / sqrtf(sum);
    }
}

PPRet pp_thunk_vec3_inv_len(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_vec3_inv_len(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vec3_inv_len = { "vec3_inv_len", 0x8008B424u, "i", 'f', 32, pp_thunk_vec3_inv_len, 'g' };
