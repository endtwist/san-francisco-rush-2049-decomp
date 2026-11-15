/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DD45C
 *   ROM addr : 0x800DD45C   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800DD45C.c (byte-matched; lock src/blob/func_800DD45C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DD45C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800DD45C(s32 arg0);

/* func_800DD45C @ 0x800DD45C: mechanically ported by port.py */
void pp_func_800DD45C(s32 arg0)
{
    {
        s32 i;
        u32 d = (u32)(((u32)((((u32)((((u32)(0x80153FD8u)))) + (u32)((arg0 * 88)) * 1u)))));
        for ((i = (s32)(1)); (i >= 0); (i--))
            {
                if ((pp_ld_s32(((d + (u32)(i) * 44u) + 20 /*.f14*/)) != 0))
                    {
                        pp_st_s32(((d + (u32)(i) * 44u) + 20 /*.f14*/), 0);
                        return;
                    }
            }
    }
}

PPRet pp_thunk_func_800DD45C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DD45C((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800DD45C = { "func_800DD45C", 0x800DD45Cu, "i", 'v', 32, pp_thunk_func_800DD45C, 'g' };
