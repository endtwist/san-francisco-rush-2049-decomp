/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E313C
 *   ROM addr : 0x800E313C   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E313C.c (byte-matched; lock src/blob/func_800E313C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E313C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E313C(u32 arg0, f32 arg1, f32 arg2);

/* func_800E313C @ 0x800E313C: mechanically ported by port.py */
void pp_func_800E313C(u32 arg0, f32 arg1, f32 arg2)
{
    {
        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((1012)) * 1u)))), ((s16)(1)));
        if ((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((1012)) * 1u))))))) < 4))
            {
loop_1:
                {
                    f32 product = (f32)((((pp_ld_f32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))))))) + (u32)((12)) * 1u))))) * pp_ld_f32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u)))))))) + (u32)((164)) * 1u))))))) * pp_ld_f32(((0x80110EBCu + (u32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((9)) * 1u)))))) * 24u) + (u32)((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((1012)) * 1u))))))) + 1)) * 4u))));
                    f32 value = (f32)((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((1052)) * 1u))))) * product));
                    if ((!((value < arg1))))
                        {
                            pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((1012)) * 1u)))), ((s16)(((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((1012)) * 1u))))))) + 1)))));
                            if ((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((1012)) * 1u))))))) < 4))
                                {
                                    goto loop_1;
                                }
                        }
                }
            }
    }
}

PPRet pp_thunk_func_800E313C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E313C((u32)a[0].v.i, (f32)a[1].v.f, (f32)a[2].v.f);
    return r;
}
const PPPortInfo pp_info_func_800E313C = { "func_800E313C", 0x800E313Cu, "iff", 'v', 32, pp_thunk_func_800E313C, 'g' };
