/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C8738
 *   ROM addr : 0x800C8738   size: 60 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C8738.c (byte-matched; lock src/blob/func_800C8738.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C8738.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800C8738(s32 arg0);

/* func_800C8738 @ 0x800C8738: mechanically ported by port.py */
s32 pp_func_800C8738(s32 arg0)
{
    {
        u32 temp_t9;
        s32 var_v1;
        (var_v1 = (s32)(31));
loop_1:
        if ((((1 << ((var_v1) & 31))) & arg0))
            {
                return var_v1;
            }
        (var_v1 = (s32)((((var_v1 - 1)) & 255)));
        (temp_t9 = (u32)(((u32)(var_v1))));
        (var_v1 = (s32)(((s32)(temp_t9))));
        if ((temp_t9 == ((u32)(0))))
            {
                return 0;
            }
        goto loop_1;
    }
}

PPRet pp_thunk_func_800C8738(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800C8738((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C8738 = { "func_800C8738", 0x800C8738u, "i", 'i', 32, pp_thunk_func_800C8738, 'g' };
