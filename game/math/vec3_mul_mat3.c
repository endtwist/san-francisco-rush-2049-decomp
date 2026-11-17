/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vec3_mul_mat3
 *   ROM addr : 0x8009E820   size: 148 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_8009E820.c (byte-matched; lock src/blob/func_8009E820.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/vec3_mul_mat3.c (see docs/058). */
#include "pp_rt.h"

void pp_vec3_mul_mat3(u32 arg0, u32 arg1, u32 arg2);

/* vec3_mul_mat3 @ 0x8009E820: mechanically ported by port.py */
void pp_vec3_mul_mat3(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32(arg1 + 0 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 0 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 3 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 6 * 4u));
        pp_st_f32(arg1 + 1 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 1 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 4 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 7 * 4u));
        pp_st_f32(arg1 + 2 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 2 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 5 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 8 * 4u));
    }
}

PPRet pp_thunk_vec3_mul_mat3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vec3_mul_mat3(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_vec3_mul_mat3 = { "vec3_mul_mat3", 0x8009E820u, "iii", 'v', 32, pp_thunk_vec3_mul_mat3, 'g' };
