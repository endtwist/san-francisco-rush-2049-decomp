/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CB718
 *   ROM addr : 0x800CB718   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800CB718.c (byte-matched; lock src/blob/func_800CB718.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CB718.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800CB718(s16 arg0);

/* func_800CB718 @ 0x800CB718: mechanically ported by port.py */
void pp_func_800CB718(s16 arg0)
{
    {
        u32 temp_v0;
        (temp_v0 = (u32)(((0x801392D8u) + (u32)(arg0) * 4u)));
        ({ u32 _t1 = temp_v0; pp_st_s32(_t1, (s32)((s32)pp_ld_s32(_t1) & (s32)((~32)))); });
    }
}

PPRet pp_thunk_func_800CB718(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CB718((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CB718 = { "func_800CB718", 0x800CB718u, "i", 'v', 32, pp_thunk_func_800CB718, 'g' };
