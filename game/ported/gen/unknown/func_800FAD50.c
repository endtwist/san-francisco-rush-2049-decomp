/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FAD50
 *   ROM addr : 0x800FAD50   size: 144 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FAD50.c (byte-matched; lock src/blob/func_800FAD50.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FAD50.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800FAD50(u32 o);

/* func_800FAD50 @ 0x800FAD50: mechanically ported by port.py */
void pp_func_800FAD50(u32 o)
{
    PP_FRAME(_fp, 48);
    {
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), ((pp_ld_f32(((o + 0 /*.f*/) + (u32)(2) * 4u)) + (pp_ld_f32(((o + 0 /*.f*/) + (u32)(17) * 4u)) * 0x1.4000000000000p+6f)) + (pp_ld_f32(((o + 0 /*.f*/) + (u32)(11) * 4u)) * 0x1.4000000000000p+4f)));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((o + 0 /*.f*/) + (u32)(3) * 4u)) + 0x1.4000000000000p+2f));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), ((pp_ld_f32(((o + 0 /*.f*/) + (u32)(4) * 4u)) + (pp_ld_f32(((o + 0 /*.f*/) + (u32)(19) * 4u)) * 0x1.4000000000000p+6f)) + (pp_ld_f32(((o + 0 /*.f*/) + (u32)(13) * 4u)) * 0x1.4000000000000p+4f)));
        pp_call_v(0x800E95DCu, "iiii", "func_800E95DC", 4, pp_ai((u32)(0)), pp_ai((u32)(o)), pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))));
    }
}

PPRet pp_thunk_func_800FAD50(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800FAD50((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800FAD50 = { "func_800FAD50", 0x800FAD50u, "i", 'v', 32, pp_thunk_func_800FAD50, 'g' };
