/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A6078
 *   ROM addr : 0x800A6078   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800A6078.c (byte-matched; lock src/blob/func_800A6078.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A6078.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800A6078(s32 arg0);

/* func_800A6078 @ 0x800A6078: mechanically ported by port.py */
u32 pp_func_800A6078(s32 arg0)
{
    {
        return ((u32)(((u32)((((u32)(((arg0 * 72))) * 1u + (u32)(((u32)(0x8017A510u)))))))));
    }
}

PPRet pp_thunk_func_800A6078(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800A6078((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A6078 = { "func_800A6078", 0x800A6078u, "i", 'i', 32, pp_thunk_func_800A6078, 'g' };
