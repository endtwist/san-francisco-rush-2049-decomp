/*
 * mat3_mul — multiplies a 3x3 matrix by another one.
 *
 * out = in x m for row-major float matrices: each row of `in` is combined with the
 * columns of `m`. `out` must not overlap `m` or `in`.
 *
 * ROM: 0x800BF780 (184 bytes)
 */
#include "pp_rt.h"

void pp_mat3_mul(u32 m, u32 in, u32 out);

/* mat3_mul @ 0x800BF780 */
void pp_mat3_mul(u32 m, u32 in, u32 out)
{
    {
        s32 i;
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(out + (u32)i * 12u + 0 * 4u, (pp_ld_f32(in + (u32)i * 12u + 0 * 4u) * pp_ld_f32(m + 0 * 12u + 0 * 4u) + pp_ld_f32(in + (u32)i * 12u + 1 * 4u) * pp_ld_f32(m + 1 * 12u + 0 * 4u)) + pp_ld_f32(in + (u32)i * 12u + 2 * 4u) * pp_ld_f32(m + 2 * 12u + 0 * 4u));
                pp_st_f32(out + (u32)i * 12u + 1 * 4u, (pp_ld_f32(in + (u32)i * 12u + 0 * 4u) * pp_ld_f32(m + 0 * 12u + 1 * 4u) + pp_ld_f32(in + (u32)i * 12u + 1 * 4u) * pp_ld_f32(m + 1 * 12u + 1 * 4u)) + pp_ld_f32(in + (u32)i * 12u + 2 * 4u) * pp_ld_f32(m + 2 * 12u + 1 * 4u));
                pp_st_f32(out + (u32)i * 12u + 2 * 4u, (pp_ld_f32(in + (u32)i * 12u + 0 * 4u) * pp_ld_f32(m + 0 * 12u + 2 * 4u) + pp_ld_f32(in + (u32)i * 12u + 1 * 4u) * pp_ld_f32(m + 1 * 12u + 2 * 4u)) + pp_ld_f32(in + (u32)i * 12u + 2 * 4u) * pp_ld_f32(m + 2 * 12u + 2 * 4u));
            }
    }
}

PPRet pp_thunk_mat3_mul(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_mul(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_mat3_mul = { "mat3_mul", 0x800BF780u, "iii", 'v', 32, pp_thunk_mat3_mul, 'g' };
