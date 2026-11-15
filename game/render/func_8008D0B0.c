/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008D0B0
 *   ROM addr : 0x8008D0B0   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008D0B0.c (byte-matched; lock src/blob/func_8008D0B0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008D0B0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008D0B0(u32 arg0);

/* func_8008D0B0 @ 0x8008D0B0: mechanically ported by port.py */
void pp_func_8008D0B0(u32 arg0)
{
    {
        pp_st_u16(((u32)((((u32)(((u32)(arg0))) + (u32)((2)) * 1u)))), ((u16)(((((s32)(pp_ld_u16(((u32)((((u32)(((u32)(arg0))) + (u32)((2)) * 1u))))))) & 32767)))));
    }
}

PPRet pp_thunk_func_8008D0B0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008D0B0((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008D0B0 = { "func_8008D0B0", 0x8008D0B0u, "i", 'v', 32, pp_thunk_func_8008D0B0, 'g' };
