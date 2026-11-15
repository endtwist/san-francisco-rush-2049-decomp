/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80092484
 *   ROM addr : 0x80092484   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092484.c (byte-matched; lock src/blob/func_80092484.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80092484.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80092484(s16 arg0, s16 arg1);

/* func_80092484 @ 0x80092484: mechanically ported by port.py */
void pp_func_80092484(s16 arg0, s16 arg1)
{
    {
        u32 temp_v0;
        u32 temp_v0_2;
        if ((((s32)(arg1)) != 0))
            {
                (temp_v0 = (u32)(((0x801392D8u) + (u32)(arg0) * 4u)));
                ({ u32 _t1 = temp_v0; pp_st_s32(_t1, (s32)((u32)pp_ld_s32(_t1) & (u32)(4294934527u))); });
                return;
            }
        (temp_v0_2 = (u32)(((0x801392D8u) + (u32)(arg0) * 4u)));
        ({ u32 _t2 = temp_v0_2; pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) & (s32)((~16384)))); });
    }
}

PPRet pp_thunk_func_80092484(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80092484((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_80092484 = { "func_80092484", 0x80092484u, "ii", 'v', 32, pp_thunk_func_80092484, 'g' };
