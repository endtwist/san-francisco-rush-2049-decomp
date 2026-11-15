/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A3598
 *   ROM addr : 0x800A3598   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A3598.c (byte-matched; lock src/blob/func_800A3598.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A3598.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800A3598(s32 arg0);

/* func_800A3598 @ 0x800A3598: mechanically ported by port.py */
s32 pp_func_800A3598(s32 arg0)
{
    {
        return pp_ld_s32(((u32)((((u32)(((u32)((((((u32)(((arg0 * 772)))) + 2148794368u)))))) + (u32)((16552)) * 1u)))));
    }
}

PPRet pp_thunk_func_800A3598(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800A3598((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A3598 = { "func_800A3598", 0x800A3598u, "i", 'i', 32, pp_thunk_func_800A3598, 'g' };
