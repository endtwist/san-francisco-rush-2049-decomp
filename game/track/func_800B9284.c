/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B9284
 *   ROM addr : 0x800B9284   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800B9284.c (byte-matched; lock src/blob/func_800B9284.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B9284.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B9284(void);

/* func_800B9284 @ 0x800B9284: mechanically ported by port.py */
void pp_func_800B9284(void)
{
    {
        s32 index;
        s32 next;
        if (pp_ld_s8(0x80152570u))
            (index = (s32)((((s32)(pp_ld_s8(0x8014978Cu))) + 6)));
        else
            (index = (s32)(((s32)(pp_ld_s8(0x8014978Cu)))));
        (next = (s32)((((s32)(pp_ld_s16((0x801613D0u + (u32)(index) * 2u)))) + 1)));
        if (((next < 0) || (next >= ((s32)(pp_ld_s16((0x80117408u + (u32)(index) * 2u)))))))
            (next = (s32)(0));
        pp_st_s16((0x801613D0u + (u32)(index) * 2u), ((s16)(next)));
        pp_st_s16(0x80154348u, pp_ld_s16((pp_ld_u32((0x801173D8u + (u32)(index) * 4u)) + (u32)(next) * 2u)));
    }
}

PPRet pp_thunk_func_800B9284(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B9284();
    return r;
}
const PPPortInfo pp_info_func_800B9284 = { "func_800B9284", 0x800B9284u, "", 'v', 32, pp_thunk_func_800B9284, 'g' };
