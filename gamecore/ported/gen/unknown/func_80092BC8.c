/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80092BC8
 *   ROM addr : 0x80092BC8   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092BC8.c (byte-matched; lock src/blob/func_80092BC8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80092BC8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80092BC8(s16 arg0, u32 arg1);

/* func_80092BC8 @ 0x80092BC8: mechanically ported by port.py */
void pp_func_80092BC8(s16 arg0, u32 arg1)
{
    {
        pp_st_s32(((u32)((((u32)(((u32)((((((u32)(((((s32)(arg0)) * 68)))) + 2148728832u)))))) + (u32)(((-6336))) * 1u)))), ((s32)(pp_ld_s32(arg1))));
    }
}

PPRet pp_thunk_func_80092BC8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80092BC8((s16)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_80092BC8 = { "func_80092BC8", 0x80092BC8u, "ii", 'v', 32, pp_thunk_func_80092BC8, 'g' };
