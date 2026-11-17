/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C77C4
 *   ROM addr : 0x800C77C4   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C77C4.c (byte-matched; lock src/blob/func_800C77C4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/func_800C77C4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C77C4(u32 arg0);

/* func_800C77C4 @ 0x800C77C4: mechanically ported by port.py */
void pp_func_800C77C4(u32 arg0)
{
    {
        pp_st_s8(arg0 + 0 * 1u, 1);
        pp_st_s8(arg0 + 1 * 1u, 2);
        pp_st_s8(arg0 + 2 * 1u, 19);
        pp_st_s8(arg0 + 3 * 1u, 9);
        pp_st_s8(arg0 + 4 * 1u, 15);
        pp_st_s8(arg0 + 5 * 1u, 16);
        pp_st_s8(arg0 + 6 * 1u, 14);
        pp_st_s8(arg0 + 7 * 1u, 8);
        pp_st_s8(arg0 + 8 * 1u, 13);
        pp_st_s8(arg0 + 9 * 1u, 7);
    }
}

PPRet pp_thunk_func_800C77C4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C77C4(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C77C4 = { "func_800C77C4", 0x800C77C4u, "i", 'v', 32, pp_thunk_func_800C77C4, 'g' };
