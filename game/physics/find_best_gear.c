/*
 * find_best_gear — picks the lowest gear whose ratio product keeps the
 * scaled driveshaft speed below a limit.
 *
 * Starts at gear 1 and, while the gear is below 4, multiplies the
 * driveshaft angular velocity (+1052) by a per-gear ratio product (tune
 * and type values times a table entry at 0x80110EBC); if the result is not
 * below the second argument the gear goes up by one. The chosen gear is
 * stored in the model (+1012). The third argument is not used.
 *
 * ROM: 0x800E313C (152 bytes)
 */
#include "pp_rt.h"

void pp_find_best_gear(u32 arg0, f32 arg1, f32 arg2);


void pp_find_best_gear(u32 arg0, f32 arg1, f32 arg2)
{
    {
        pp_st_s16(arg0 + 1012 * 1u, 1);
        if (pp_ld_s16(arg0 + 1012 * 1u) < 4)
            {
loop_1:
                {
                    f32 product = (pp_ld_f32(pp_ld_u32(arg0 + 4 * 1u) + 12 * 1u) * pp_ld_f32(pp_ld_u32(arg0 + 0 * 1u) + 164 * 1u)) * pp_ld_f32(0x80110EBCu + (u32)pp_ld_s8(arg0 + 9 * 1u) * 24u + (u32)(pp_ld_s16(arg0 + 1012 * 1u) + 1) * 4u);
                    f32 value = pp_ld_f32(arg0 + 1052 * 1u) * product;
                    if (!(value < arg1))
                        {
                            pp_st_s16(arg0 + 1012 * 1u, (s16)(pp_ld_s16(arg0 + 1012 * 1u) + 1));
                            if (pp_ld_s16(arg0 + 1012 * 1u) < 4)
                                {
                                    goto loop_1;
                                }
                        }
                }
            }
    }
}

PPRet pp_thunk_find_best_gear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_find_best_gear(a[0].v.i, a[1].v.f, a[2].v.f);
    return r;
}
const PPPortInfo pp_info_find_best_gear = { "find_best_gear", 0x800E313Cu, "iff", 'v', 32, pp_thunk_find_best_gear, 'g' };
