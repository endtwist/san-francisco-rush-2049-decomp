/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A7884
 *   ROM addr : 0x800A7884   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A7884.c (byte-matched; lock src/blob/func_800A7884.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A7884.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800A7884(s16 arg0);

/* func_800A7884 @ 0x800A7884: mechanically ported by port.py */
u32 pp_func_800A7884(s16 arg0)
{
    {
        return ((u32)(((u32)((((u32)((((((s32)(arg0)) * 68)) + 60)) * 1u + (u32)(((u32)(0x8012E700u)))))))));
    }
}

PPRet pp_thunk_func_800A7884(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800A7884((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A7884 = { "func_800A7884", 0x800A7884u, "i", 'i', 32, pp_thunk_func_800A7884, 'g' };
