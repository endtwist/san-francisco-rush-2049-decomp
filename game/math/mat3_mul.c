/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : mat3_mul
 *   ROM addr : 0x800BF780   size: 184 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800BF780.c (byte-matched; lock src/blob/func_800BF780.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/mat3_mul.c (see docs/058). */
#include "pp_rt.h"

void pp_mat3_mul(u32 m, u32 in, u32 out);

/* mat3_mul @ 0x800BF780: mechanically ported by port.py */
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
