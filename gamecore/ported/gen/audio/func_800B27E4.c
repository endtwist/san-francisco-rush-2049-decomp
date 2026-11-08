/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B27E4
 *   ROM addr : 0x800B27E4   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B27E4.c (byte-matched; lock src/blob/func_800B27E4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B27E4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B27E4(s32 arg0);

/* func_800B27E4 @ 0x800B27E4: mechanically ported by port.py */
void pp_func_800B27E4(s32 arg0)
{
    {
        s16 i;
        u32 p;
        (p = (u32)(((u32)(((u32)(arg0))) + (u32)(272) * 1u)));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 21); (i++))
            {
                (p += (u32)(24) * 1u);
                pp_st_s32(((u32)((((u32)(p) - (u32)(4) * 1u)))), 0);
                pp_st_s16(((u32)((((u32)(p) - (u32)(18) * 1u)))), ((s16)((-1))));
            }
    }
}

PPRet pp_thunk_func_800B27E4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B27E4((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B27E4 = { "func_800B27E4", 0x800B27E4u, "i", 'v', 32, pp_thunk_func_800B27E4, 'g' };
