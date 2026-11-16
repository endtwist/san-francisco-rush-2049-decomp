/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : param_reshuffle_wrapper
 *   ROM addr : 0x800985F4   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/param_reshuffle_wrapper.c (byte-matched; lock src/blob/param_reshuffle_wrapper.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/param_reshuffle_wrapper.c (see docs/058). */
#include "pp_rt.h"

void pp_param_reshuffle_wrapper(u32 arg0, u32 arg1);

/* param_reshuffle_wrapper @ 0x800985F4: mechanically ported by port.py */
void pp_param_reshuffle_wrapper(u32 arg0, u32 arg1)
{
    PP_FRAME(_fp, 8);
    {
        pp_st_s32((_fp + 0), 0);
        pp_call_v(0x80098574u, "iiii", "camera_update_a", 4, pp_ai((u32)(((s32)(arg0)))), pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u))))))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(arg1)));
    }
}

PPRet pp_thunk_param_reshuffle_wrapper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_param_reshuffle_wrapper((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_param_reshuffle_wrapper = { "param_reshuffle_wrapper", 0x800985F4u, "ii", 'v', 32, pp_thunk_param_reshuffle_wrapper, 'g' };
