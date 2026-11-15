/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : input_new_data_wrapper
 *   ROM addr : 0x80094F88   size: 60 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/input_new_data_wrapper.c (byte-matched; lock src/blob/input_new_data_wrapper.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/input_new_data_wrapper.c (see docs/058). */
#include "pp_rt.h"

s8 pp_input_new_data_wrapper(u32 arg0, s32 arg1);

/* input_new_data_wrapper @ 0x80094F88: mechanically ported by port.py */
s8 pp_input_new_data_wrapper(u32 arg0, s32 arg1)
{
    {
        if ((arg1 != ((s32)(pp_ld_s8((arg0 + (u32)(26) * 1u))))))
            {
                pp_st_s8((arg0 + (u32)(26) * 1u), ((s8)(arg1)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(((u32)(arg0)))));
            }
        return pp_ld_s8((arg0 + (u32)(26) * 1u));
    }
}

PPRet pp_thunk_input_new_data_wrapper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_input_new_data_wrapper((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_input_new_data_wrapper = { "input_new_data_wrapper", 0x80094F88u, "ii", 'i', 8, pp_thunk_input_new_data_wrapper, 'g' };
