/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BDEB0
 *   ROM addr : 0x800BDEB0   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/func_800BDEB0.c (byte-matched; lock src/blob/func_800BDEB0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BDEB0.c (see docs/058). */
#include "pp_rt.h"

s8 pp_func_800BDEB0(void);

/* func_800BDEB0 @ 0x800BDEB0: mechanically ported by port.py */
s8 pp_func_800BDEB0(void)
{
    {
        return pp_ld_s8(0x80149B70u);
    }
}

PPRet pp_thunk_func_800BDEB0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800BDEB0();
    return r;
}
const PPPortInfo pp_info_func_800BDEB0 = { "func_800BDEB0", 0x800BDEB0u, "", 'i', 8, pp_thunk_func_800BDEB0, 'g' };
