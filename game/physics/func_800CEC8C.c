/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CEC8C
 *   ROM addr : 0x800CEC8C   size: 176 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800CEC8C.c (byte-matched; lock src/blob/func_800CEC8C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CEC8C.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800CEC8C(u32 arg0, u32 arg1, f32 arg2);

/* func_800CEC8C @ 0x800CEC8C: mechanically ported by port.py */
s32 pp_func_800CEC8C(u32 arg0, u32 arg1, f32 arg2)
{
    {
        f32 temp_f0;
        f32 temp_f0_2;
        f32 temp_f0_3;
        (temp_f0 = (f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((0)) * 1u)))))));
        if ((((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((244)) * 1u))))) < temp_f0)) || ((temp_f0 < pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((280)) * 1u)))))))))
            {
                return 0;
            }
        (temp_f0_2 = (f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((4)) * 1u)))))));
        if ((((arg2 < temp_f0_2)) || ((temp_f0_2 < (-0x1.0000000000000p+0f)))))
            {
                return 0;
            }
        (temp_f0_3 = (f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((8)) * 1u)))))));
        if ((((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((252)) * 1u))))) < temp_f0_3)) || ((temp_f0_3 < pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((288)) * 1u)))))))))
            {
                return 0;
            }
        return 1;
    }
}

PPRet pp_thunk_func_800CEC8C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800CEC8C((u32)a[0].v.i, (u32)a[1].v.i, (f32)a[2].v.f);
    return r;
}
const PPPortInfo pp_info_func_800CEC8C = { "func_800CEC8C", 0x800CEC8Cu, "iif", 'i', 32, pp_thunk_func_800CEC8C, 'g' };
