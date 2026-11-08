/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008C874
 *   ROM addr : 0x8008C874   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008C874.c (byte-matched; lock src/blob/func_8008C874.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008C874.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008C874(u32 arg0);

/* func_8008C874 @ 0x8008C874: mechanically ported by port.py */
void pp_func_8008C874(u32 arg0)
{
    {
        pp_st_u16(((u32)((((u32)(((u32)(arg0))) + (u32)((2)) * 1u)))), ((u16)(((((s32)(pp_ld_u16(((u32)((((u32)(((u32)(arg0))) + (u32)((2)) * 1u))))))) | 32768)))));
    }
}

PPRet pp_thunk_func_8008C874(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008C874((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008C874 = { "func_8008C874", 0x8008C874u, "i", 'v', 32, pp_thunk_func_8008C874, 'g' };
