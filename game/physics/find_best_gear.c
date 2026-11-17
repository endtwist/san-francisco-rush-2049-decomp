/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : find_best_gear
 *   ROM addr : 0x800E313C   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E313C.c (byte-matched; lock src/blob/func_800E313C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/find_best_gear.c (see docs/058). */
#include "pp_rt.h"

void pp_find_best_gear(u32 arg0, f32 arg1, f32 arg2);

/* find_best_gear @ 0x800E313C: mechanically ported by port.py */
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
