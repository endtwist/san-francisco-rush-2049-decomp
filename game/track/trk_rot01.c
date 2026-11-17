/*
 * trk_rot01 — rotates the first two rows of a 3x3 matrix.
 *
 * Arguments are a sine, a cosine and the matrix. For each column, row 0 becomes
 * row0 * cos - row1 * sin and row 1 becomes row1 * cos + row0 * sin.
 *
 * ROM: 0x800AD090 (152 bytes)
 */
#include "pp_rt.h"

void pp_trk_rot01(f32 sine, f32 cosine, u32 m);

/* trk_rot01 @ 0x800AD090 */
void pp_trk_rot01(f32 sine, f32 cosine, u32 m)
{
    {
        f32 result;
        result = pp_ld_f32(m + 0 * 12u + 0 * 4u) * cosine - pp_ld_f32(m + 1 * 12u + 0 * 4u) * sine;
        pp_st_f32(m + 1 * 12u + 0 * 4u, pp_ld_f32(m + 1 * 12u + 0 * 4u) * cosine + pp_ld_f32(m + 0 * 12u + 0 * 4u) * sine);
        pp_st_f32(m + 0 * 12u + 0 * 4u, result);
        result = pp_ld_f32(m + 0 * 12u + 1 * 4u) * cosine - pp_ld_f32(m + 1 * 12u + 1 * 4u) * sine;
        pp_st_f32(m + 1 * 12u + 1 * 4u, pp_ld_f32(m + 1 * 12u + 1 * 4u) * cosine + pp_ld_f32(m + 0 * 12u + 1 * 4u) * sine);
        pp_st_f32(m + 0 * 12u + 1 * 4u, result);
        result = pp_ld_f32(m + 0 * 12u + 2 * 4u) * cosine - pp_ld_f32(m + 1 * 12u + 2 * 4u) * sine;
        pp_st_f32(m + 1 * 12u + 2 * 4u, pp_ld_f32(m + 1 * 12u + 2 * 4u) * cosine + pp_ld_f32(m + 0 * 12u + 2 * 4u) * sine);
        pp_st_f32(m + 0 * 12u + 2 * 4u, result);
    }
}

PPRet pp_thunk_trk_rot01(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_trk_rot01(a[0].v.f, a[1].v.f, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_trk_rot01 = { "trk_rot01", 0x800AD090u, "ffi", 'v', 32, pp_thunk_trk_rot01, 'g' };
