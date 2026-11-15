/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A13C4
 *   ROM addr : 0x800A13C4   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A13C4.c (byte-matched; lock src/blob/func_800A13C4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A13C4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A13C4(s32 index, u32 value);

/* func_800A13C4 @ 0x800A13C4: mechanically ported by port.py */
void pp_func_800A13C4(s32 index, u32 value)
{
    {
        pp_st_u8((0x801440ADu + (u32)((index * 772)) * 1u), ((u8)(value)));
    }
}

PPRet pp_thunk_func_800A13C4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A13C4((s32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A13C4 = { "func_800A13C4", 0x800A13C4u, "ii", 'v', 32, pp_thunk_func_800A13C4, 'g' };
