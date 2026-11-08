/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BF780
 *   ROM addr : 0x800BF780   size: 184 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800BF780.c (byte-matched; lock src/blob/func_800BF780.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BF780.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800BF780(u32 m, u32 in, u32 out);

/* func_800BF780 @ 0x800BF780: mechanically ported by port.py */
void pp_func_800BF780(u32 m, u32 in, u32 out)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                pp_st_f32(((out + (u32)(i) * 12u) + (u32)(0) * 4u), (((pp_ld_f32(((in + (u32)(i) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((m + (u32)(0) * 12u) + (u32)(0) * 4u))) + (pp_ld_f32(((in + (u32)(i) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((m + (u32)(1) * 12u) + (u32)(0) * 4u)))) + (pp_ld_f32(((in + (u32)(i) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(0) * 4u)))));
                pp_st_f32(((out + (u32)(i) * 12u) + (u32)(1) * 4u), (((pp_ld_f32(((in + (u32)(i) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((m + (u32)(0) * 12u) + (u32)(1) * 4u))) + (pp_ld_f32(((in + (u32)(i) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((m + (u32)(1) * 12u) + (u32)(1) * 4u)))) + (pp_ld_f32(((in + (u32)(i) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(1) * 4u)))));
                pp_st_f32(((out + (u32)(i) * 12u) + (u32)(2) * 4u), (((pp_ld_f32(((in + (u32)(i) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((m + (u32)(0) * 12u) + (u32)(2) * 4u))) + (pp_ld_f32(((in + (u32)(i) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((m + (u32)(1) * 12u) + (u32)(2) * 4u)))) + (pp_ld_f32(((in + (u32)(i) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(2) * 4u)))));
            }
    }
}

PPRet pp_thunk_func_800BF780(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800BF780((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BF780 = { "func_800BF780", 0x800BF780u, "iii", 'v', 32, pp_thunk_func_800BF780, 'g' };
