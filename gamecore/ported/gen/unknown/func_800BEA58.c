/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BEA58
 *   ROM addr : 0x800BEA58   size: 20 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BEA58.c (byte-matched; lock src/blob/func_800BEA58.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BEA58.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800BEA58(u32 arg0);

/* func_800BEA58 @ 0x800BEA58: mechanically ported by port.py */
void pp_func_800BEA58(u32 arg0)
{
    {
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((100)) * 1u)))), ((s8)(2)));
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((96)) * 1u)))), (-1));
    }
}

PPRet pp_thunk_func_800BEA58(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800BEA58((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BEA58 = { "func_800BEA58", 0x800BEA58u, "i", 'v', 32, pp_thunk_func_800BEA58, 'g' };
