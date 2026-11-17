/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vec3_mul_mat3_signed
 *   ROM addr : 0x8008C544   size: 156 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008C544.c (byte-matched; lock src/blob/func_8008C544.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/vec3_mul_mat3_signed.c (see docs/058). */
#include "pp_rt.h"

void pp_vec3_mul_mat3_signed(u32 v, u32 out, u32 m);

/* vec3_mul_mat3_signed @ 0x8008C544: mechanically ported by port.py */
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
