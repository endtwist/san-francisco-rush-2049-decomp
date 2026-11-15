/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : fcvt_wrapper
 *   ROM addr : 0x800B4360   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/fcvt_wrapper.c (byte-matched; lock src/blob/fcvt_wrapper.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/fcvt_wrapper.c (see docs/058). */
#include "pp_rt.h"

void pp_fcvt_wrapper(s32 arg0, s32 _a_arg1);

/* fcvt_wrapper @ 0x800B4360: mechanically ported by port.py */
void pp_fcvt_wrapper(s32 arg0, s32 _a_arg1)
{
    PP_FRAME(_fp, 8);
    pp_st_s32(_fp + 0, _a_arg1);
    {
        ((s32)pp_call_i(0x80002CD0u, "iii", "fcvt", 3, pp_ai((u32)(arg0)), pp_ai((u32)(pp_ld_s32((_fp + 0)))), pp_ai((u32)(((u32)(((u32)(((u32)(((_fp + 0))))) + (u32)(4) * 1u)))))));
    }
}

PPRet pp_thunk_fcvt_wrapper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_fcvt_wrapper((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_fcvt_wrapper = { "fcvt_wrapper", 0x800B4360u, "ii", 'v', 32, pp_thunk_fcvt_wrapper, 'g' };
