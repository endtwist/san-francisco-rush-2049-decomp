/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008FFB8
 *   ROM addr : 0x8008FFB8   size: 24 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008FFB8.c (byte-matched; lock src/blob/func_8008FFB8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008FFB8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008FFB8(u32 arg0);

/* func_8008FFB8 @ 0x8008FFB8: mechanically ported by port.py */
void pp_func_8008FFB8(u32 arg0)
{
    {
        pp_st_s32(arg0, pp_ld_s32(0x801391F0u));
        pp_st_s32(0x801391F0u, ((s32)(arg0)));
    }
}

PPRet pp_thunk_func_8008FFB8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008FFB8((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008FFB8 = { "func_8008FFB8", 0x8008FFB8u, "i", 'v', 32, pp_thunk_func_8008FFB8, 'g' };
