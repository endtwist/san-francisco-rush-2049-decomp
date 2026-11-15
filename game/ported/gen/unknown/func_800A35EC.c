/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A35EC
 *   ROM addr : 0x800A35EC   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A35EC.c (byte-matched; lock src/blob/func_800A35EC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A35EC.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800A35EC(s32 arg0);

/* func_800A35EC @ 0x800A35EC: mechanically ported by port.py */
s32 pp_func_800A35EC(s32 arg0)
{
    {
        return 1;
    }
}

PPRet pp_thunk_func_800A35EC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800A35EC((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A35EC = { "func_800A35EC", 0x800A35ECu, "i", 'i', 32, pp_thunk_func_800A35EC, 'g' };
