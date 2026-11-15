/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C8774
 *   ROM addr : 0x800C8774   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C8774.c (byte-matched; lock src/blob/func_800C8774.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C8774.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C8774(u32 arg0, s32 arg1);

/* func_800C8774 @ 0x800C8774: mechanically ported by port.py */
void pp_func_800C8774(u32 arg0, s32 arg1)
{
    {
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u)))), 0);
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), 0);
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u)))), arg1);
    }
}

PPRet pp_thunk_func_800C8774(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C8774((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C8774 = { "func_800C8774", 0x800C8774u, "ii", 'v', 32, pp_thunk_func_800C8774, 'g' };
