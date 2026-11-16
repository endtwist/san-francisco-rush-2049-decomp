/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C77C4
 *   ROM addr : 0x800C77C4   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C77C4.c (byte-matched; lock src/blob/func_800C77C4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C77C4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C77C4(u32 arg0);

/* func_800C77C4 @ 0x800C77C4: mechanically ported by port.py */
void pp_func_800C77C4(u32 arg0)
{
    {
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u)))), ((s8)(1)));
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((1)) * 1u)))), ((s8)(2)));
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((2)) * 1u)))), ((s8)(19)));
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((3)) * 1u)))), ((s8)(9)));
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), ((s8)(15)));
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((5)) * 1u)))), ((s8)(16)));
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((6)) * 1u)))), ((s8)(14)));
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((7)) * 1u)))), ((s8)(8)));
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u)))), ((s8)(13)));
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((9)) * 1u)))), ((s8)(7)));
    }
}

PPRet pp_thunk_func_800C77C4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C77C4((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C77C4 = { "func_800C77C4", 0x800C77C4u, "i", 'v', 32, pp_thunk_func_800C77C4, 'g' };
