/*
 * vec3_normalize — normalises a 3D float vector in place and returns its length.
 *
 * A vector no longer than the constant at 0x8012394C is left unchanged and 0 is
 * returned. The file holds a private sqrt-of-sum-of-squares helper.
 *
 * ROM: 0x8008E0B8 (140 bytes)  vec3_normalize
 * ROM: 0x8008E098 (32 bytes)  vec3_length_xyz
 */
#include "pp_rt.h"

static f32 pp_vec3_length_xyz(f32 x, f32 y, f32 z);
f32 pp_vec3_normalize(u32 v);

static /* vec3_length_xyz @ 0x8008E098 */
f32 pp_vec3_length_xyz(f32 x, f32 y, f32 z)
{
    {
        return sqrtf((x * x + y * y) + z * z);
    }
}

/* vec3_normalize @ 0x8008E0B8 */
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
