/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vec3_normalize
 *   ROM addr : 0x8008E0B8   size: 140 bytes   image: game (0x80086A50)
 *   subsystem: math
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_vector_normalize/group.c (byte-matched; lock src/blob/groups/frontier_vector_normalize/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/vec3_normalize.c (see docs/058). */
#include "pp_rt.h"

static f32 pp_vec3_length_xyz(f32 x, f32 y, f32 z);
f32 pp_vec3_normalize(u32 v);

static /* vec3_length_xyz @ 0x8008E098: mechanically ported by port.py */
f32 pp_vec3_length_xyz(f32 x, f32 y, f32 z)
{
    {
        return sqrtf((x * x + y * y) + z * z);
    }
}

/* vec3_normalize @ 0x8008E0B8: mechanically ported by port.py */
f32 pp_vec3_normalize(u32 v)
{
    {
        f32 length;
        f32 inverse_length;
        length = pp_vec3_length_xyz(pp_ld_f32(v + 0 * 4u), pp_ld_f32(v + 1 * 4u), pp_ld_f32(v + 2 * 4u));
        if (length <= pp_ld_f32(0x8012394Cu))
            {
                return 0.0f;
            }
        inverse_length = 1.0f / length;
        pp_st_f32(v + 0 * 4u, pp_ld_f32(v + 0 * 4u) * inverse_length);
        pp_st_f32(v + 1 * 4u, pp_ld_f32(v + 1 * 4u) * inverse_length);
        pp_st_f32(v + 2 * 4u, pp_ld_f32(v + 2 * 4u) * inverse_length);
        return length;
    }
}

PPRet pp_thunk_vec3_normalize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_vec3_normalize(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vec3_normalize = { "vec3_normalize", 0x8008E0B8u, "i", 'f', 32, pp_thunk_vec3_normalize, 'g' };
