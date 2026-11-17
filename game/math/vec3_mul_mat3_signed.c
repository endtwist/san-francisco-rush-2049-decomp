/*
 * vec3_mul_mat3_signed — row vector times a 3x3 matrix with sign flips.
 *
 * Like vec3_mul_mat3, but the terms carry signs: result x = v0*m00 - v1*m10 - v2*m20,
 * result y = -v0*m01 + v1*m11 + v2*m21 and result z = -v0*m02 + v1*m12 + v2*m22.
 *
 * ROM: 0x8008C544 (156 bytes)
 */
#include "pp_rt.h"

void pp_vec3_mul_mat3_signed(u32 v, u32 out, u32 m);

/* vec3_mul_mat3_signed @ 0x8008C544 */
void pp_vec3_mul_mat3_signed(u32 v, u32 out, u32 m)
{
    {
        pp_st_f32(out + 0 * 4u, (pp_ld_f32(v + 0 * 4u) * pp_ld_f32(m + 0 * 4u) - pp_ld_f32(v + 1 * 4u) * pp_ld_f32(m + 3 * 4u)) - pp_ld_f32(v + 2 * 4u) * pp_ld_f32(m + 6 * 4u));
        pp_st_f32(out + 1 * 4u, (-pp_ld_f32(v + 0 * 4u) * pp_ld_f32(m + 1 * 4u) + pp_ld_f32(v + 1 * 4u) * pp_ld_f32(m + 4 * 4u)) + pp_ld_f32(v + 2 * 4u) * pp_ld_f32(m + 7 * 4u));
        pp_st_f32(out + 2 * 4u, (-pp_ld_f32(v + 0 * 4u) * pp_ld_f32(m + 2 * 4u) + pp_ld_f32(v + 1 * 4u) * pp_ld_f32(m + 5 * 4u)) + pp_ld_f32(v + 2 * 4u) * pp_ld_f32(m + 8 * 4u));
    }
}

PPRet pp_thunk_vec3_mul_mat3_signed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vec3_mul_mat3_signed(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_vec3_mul_mat3_signed = { "vec3_mul_mat3_signed", 0x8008C544u, "iii", 'v', 32, pp_thunk_vec3_mul_mat3_signed, 'g' };
