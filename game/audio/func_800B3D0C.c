/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B3D0C
 *   ROM addr : 0x800B3D0C   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B3D0C.c (byte-matched; lock src/blob/func_800B3D0C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B3D0C.c (see docs/058). */
#include "pp_rt.h"

s8 pp_func_800B3D0C(void);

/* func_800B3D0C @ 0x800B3D0C: mechanically ported by port.py */
s8 pp_func_800B3D0C(void)
{
    {
        return pp_ld_s8(0x80149B60u);
    }
}

PPRet pp_thunk_func_800B3D0C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800B3D0C();
    return r;
}
const PPPortInfo pp_info_func_800B3D0C = { "func_800B3D0C", 0x800B3D0Cu, "", 'i', 8, pp_thunk_func_800B3D0C, 'g' };
