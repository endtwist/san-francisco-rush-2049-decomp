/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B5570
 *   ROM addr : 0x800B5570   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800B5570.c (byte-matched; lock src/blob/func_800B5570.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B5570.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B5570(s32 arg0);

/* func_800B5570 @ 0x800B5570: mechanically ported by port.py */
void pp_func_800B5570(s32 arg0)
{
    {
        pp_st_s32(0x801174B8u, arg0);
    }
}

PPRet pp_thunk_func_800B5570(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B5570((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B5570 = { "func_800B5570", 0x800B5570u, "i", 'v', 32, pp_thunk_func_800B5570, 'g' };
