/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A473C
 *   ROM addr : 0x800A473C   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A473C.c (byte-matched; lock src/blob/func_800A473C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A473C.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800A473C(u32 arg0, u32 arg1);

/* func_800A473C @ 0x800A473C: mechanically ported by port.py */
u32 pp_func_800A473C(u32 arg0, u32 arg1)
{
    {
        u32 r = (u32)(arg0);
        while ((((s32)((pp_st_u8((arg0++), pp_ld_u8((arg1++)))))) != 0))
            {
            }
        return r;
    }
}

PPRet pp_thunk_func_800A473C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800A473C((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A473C = { "func_800A473C", 0x800A473Cu, "ii", 'i', 32, pp_thunk_func_800A473C, 'g' };
