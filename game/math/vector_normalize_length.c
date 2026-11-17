/*
 * vector_normalize_length — builds an orthonormal basis from a direction.
 *
 * `dir` is the direction vector and `m` the 3x3 matrix to fill. Row 2 is the
 * normalised direction. Row 0 starts as (dir.z, 0, -dir.x), is normalised (or set to
 * the fixed vector at 0x801141C8 when it is shorter than 0.01, i.e. the direction
 * is vertical), row 1 is the cross product of row 2 and row 0, and row 0 is
 * recomputed as the cross product of rows 1 and 2.
 *
 * ROM: 0x8008B4C4 (380 bytes)
 */
#include "pp_rt.h"

void pp_vector_normalize_length(u32 dir, u32 m);

/* vector_normalize_length @ 0x8008B4C4 */
void pp_vector_normalize_length(u32 dir, u32 m)
{
    {
        f32 len;
        f32 inv;
        pp_st_f32(m + 2 * 12u + 0 * 4u, pp_ld_f32(dir + 0 * 4u));
        pp_st_f32(m + 2 * 12u + 1 * 4u, pp_ld_f32(dir + 1 * 4u));
        pp_st_f32(m + 2 * 12u + 2 * 4u, pp_ld_f32(dir + 2 * 4u));
        pp_call_v(0x8008B474u, "ii", "vector_copy_scale", 2, pp_ai(m + 2 * 12u), pp_ai(m + 2 * 12u));
        pp_st_f32(m + 0 * 12u + 0 * 4u, pp_ld_f32(dir + 2 * 4u));
        pp_st_f32(m + 0 * 12u + 1 * 4u, 0.0f);
        pp_st_f32(m + 0 * 12u + 2 * 4u, -pp_ld_f32(dir + 0 * 4u));
        len = pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(m + 0 * 12u));
        if (len <= 0.01f)
            {
                pp_st_f32(m + 0 * 12u + 0 * 4u, pp_ld_f32(0x801141C8u + 0 * 4u));
                pp_st_f32(m + 0 * 12u + 1 * 4u, pp_ld_f32(0x801141C8u + 1 * 4u));
                pp_st_f32(m + 0 * 12u + 2 * 4u, pp_ld_f32(0x801141C8u + 2 * 4u));
            }
        else
            {
                inv = 1.0f / len;
                pp_st_f32(m + 0 * 12u + 0 * 4u, pp_ld_f32(m + 0 * 12u + 0 * 4u) * inv);
                pp_st_f32(m + 0 * 12u + 1 * 4u, pp_ld_f32(m + 0 * 12u + 1 * 4u) * inv);
                pp_st_f32(m + 0 * 12u + 2 * 4u, pp_ld_f32(m + 0 * 12u + 2 * 4u) * inv);
            }
        pp_st_f32(m + 1 * 12u + 0 * 4u, pp_ld_f32(m + 2 * 12u + 1 * 4u) * pp_ld_f32(m + 0 * 12u + 2 * 4u) - pp_ld_f32(m + 2 * 12u + 2 * 4u) * pp_ld_f32(m + 0 * 12u + 1 * 4u));
        pp_st_f32(m + 1 * 12u + 1 * 4u, pp_ld_f32(m + 2 * 12u + 2 * 4u) * pp_ld_f32(m + 0 * 12u + 0 * 4u) - pp_ld_f32(m + 2 * 12u + 0 * 4u) * pp_ld_f32(m + 0 * 12u + 2 * 4u));
        pp_st_f32(m + 1 * 12u + 2 * 4u, pp_ld_f32(m + 2 * 12u + 0 * 4u) * pp_ld_f32(m + 0 * 12u + 1 * 4u) - pp_ld_f32(m + 2 * 12u + 1 * 4u) * pp_ld_f32(m + 0 * 12u + 0 * 4u));
        pp_st_f32(m + 0 * 12u + 0 * 4u, pp_ld_f32(m + 1 * 12u + 1 * 4u) * pp_ld_f32(m + 2 * 12u + 2 * 4u) - pp_ld_f32(m + 1 * 12u + 2 * 4u) * pp_ld_f32(m + 2 * 12u + 1 * 4u));
        pp_st_f32(m + 0 * 12u + 1 * 4u, pp_ld_f32(m + 1 * 12u + 2 * 4u) * pp_ld_f32(m + 2 * 12u + 0 * 4u) - pp_ld_f32(m + 1 * 12u + 0 * 4u) * pp_ld_f32(m + 2 * 12u + 2 * 4u));
        pp_st_f32(m + 0 * 12u + 2 * 4u, pp_ld_f32(m + 1 * 12u + 0 * 4u) * pp_ld_f32(m + 2 * 12u + 1 * 4u) - pp_ld_f32(m + 1 * 12u + 1 * 4u) * pp_ld_f32(m + 2 * 12u + 0 * 4u));
    }
}

PPRet pp_thunk_vector_normalize_length(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vector_normalize_length(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_vector_normalize_length = { "vector_normalize_length", 0x8008B4C4u, "ii", 'v', 32, pp_thunk_vector_normalize_length, 'g' };
