/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80096238
 *   ROM addr : 0x80096238   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80096238.c (byte-matched; lock src/blob/func_80096238.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80096238.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80096238(void);

/* func_80096238 @ 0x80096238: mechanically ported by port.py */
void pp_func_80096238(void)
{
    {
        s32 new_var;
        if ((pp_ld_s32(0x8011EAA0u) != ((-1))))
            {
                (new_var = (s32)(pp_ld_s32(0x8011EAA0u)));
                ((s32)pp_call_i(0x80018E2Cu, "ii", "func_80018e2c", 2, pp_ai((u32)(new_var)), pp_ai((u32)(pp_ld_s32(0x8011EAA0u)))));
                ((s32)pp_call_i(0x800154A4u, "", "func_800154a4", 0));
                pp_call_v(0x80096130u, "i", "func_80096130", 1, pp_ai((u32)(pp_ld_s32(0x80151AD4u))));
                pp_st_s32(0x8011EAA0u, (-1));
            }
    }
}

PPRet pp_thunk_func_80096238(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80096238();
    return r;
}
const PPPortInfo pp_info_func_80096238 = { "func_80096238", 0x80096238u, "", 'v', 32, pp_thunk_func_80096238, 'g' };
