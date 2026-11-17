/*
 * mat3_rot02 — rotates a matrix's rows 0 and 2 in place by a given sine and cosine.
 *
 * For each of the three columns it replaces (m[0][c], m[2][c]) with
 * (m[0][c]*cos + m[2][c]*sin, m[2][c]*cos - m[0][c]*sin): a rotation about the
 * y axis with the sine and cosine supplied by the caller.
 *
 * ROM: 0x800C40E8 (152 bytes)
 */
#include "pp_rt.h"

void pp_mat3_rot02(f32 sine, f32 cosine, u32 m);

/* mat3_rot02 @ 0x800C40E8 */
void pp_mat3_rot02(f32 sine, f32 cosine, u32 m)
{
    {
        f32 result;
        result = pp_ld_f32(m + 0 * 12u + 0 * 4u) * cosine + pp_ld_f32(m + 2 * 12u + 0 * 4u) * sine;
        pp_st_f32(m + 2 * 12u + 0 * 4u, pp_ld_f32(m + 2 * 12u + 0 * 4u) * cosine - pp_ld_f32(m + 0 * 12u + 0 * 4u) * sine);
        pp_st_f32(m + 0 * 12u + 0 * 4u, result);
        result = pp_ld_f32(m + 0 * 12u + 1 * 4u) * cosine + pp_ld_f32(m + 2 * 12u + 1 * 4u) * sine;
        pp_st_f32(m + 2 * 12u + 1 * 4u, pp_ld_f32(m + 2 * 12u + 1 * 4u) * cosine - pp_ld_f32(m + 0 * 12u + 1 * 4u) * sine);
        pp_st_f32(m + 0 * 12u + 1 * 4u, result);
        result = pp_ld_f32(m + 0 * 12u + 2 * 4u) * cosine + pp_ld_f32(m + 2 * 12u + 2 * 4u) * sine;
        pp_st_f32(m + 2 * 12u + 2 * 4u, pp_ld_f32(m + 2 * 12u + 2 * 4u) * cosine - pp_ld_f32(m + 0 * 12u + 2 * 4u) * sine);
        pp_st_f32(m + 0 * 12u + 2 * 4u, result);
    }
}

PPRet pp_thunk_mat3_rot02(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_rot02(a[0].v.f, a[1].v.f, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_mat3_rot02 = { "mat3_rot02", 0x800C40E8u, "ffi", 'v', 32, pp_thunk_mat3_rot02, 'g' };
