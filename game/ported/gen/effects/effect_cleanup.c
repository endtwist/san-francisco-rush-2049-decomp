/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : effect_cleanup
 *   ROM addr : 0x800C55E4   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: effects
 *   source   : SFRush2049-decomp/src/blob/effect_cleanup.c (byte-matched; lock src/blob/effect_cleanup.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/effect_cleanup.c (see docs/058). */
#include "pp_rt.h"

void pp_effect_cleanup(s8 arg0, s8 arg1, s8 arg2);

/* effect_cleanup @ 0x800C55E4: mechanically ported by port.py */
void pp_effect_cleanup(s8 arg0, s8 arg1, s8 arg2)
{
    {
        if ((((pp_ld_s32(0x8014A110u) == 6)) || ((pp_ld_s32(0x8014A110u) == 4))))
            {
                ((s32)pp_call_i(0x803914B4u, "iii", "func_803914b4", 3, pp_ai((u32)(arg0)), pp_ai((u32)(arg1)), pp_ai((u32)(arg2))));
            }
    }
}

PPRet pp_thunk_effect_cleanup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_effect_cleanup((s8)a[0].v.i, (s8)a[1].v.i, (s8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_effect_cleanup = { "effect_cleanup", 0x800C55E4u, "iii", 'v', 32, pp_thunk_effect_cleanup, 'g' };
