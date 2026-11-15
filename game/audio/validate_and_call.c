/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : validate_and_call
 *   ROM addr : 0x80095120   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/validate_and_call.c (byte-matched; lock src/blob/validate_and_call.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/validate_and_call.c (see docs/058). */
#include "pp_rt.h"

s32 pp_validate_and_call(u32 arg0, u32 arg1);

/* validate_and_call @ 0x80095120: mechanically ported by port.py */
s32 pp_validate_and_call(u32 arg0, u32 arg1)
{
    {
        if ((((arg0 == ((u32)((((u32)(0))))))) || ((arg1 == ((u32)((((u32)(0)))))))))
            {
                return (-1);
            }
        return ((s32)pp_call_i(0x800950ACu, "iii", "func_800950AC", 3, pp_ai((u32)(arg0)), pp_ai((u32)(arg1)), pp_ai((u32)(15))));
    }
}

PPRet pp_thunk_validate_and_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_validate_and_call((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_validate_and_call = { "validate_and_call", 0x80095120u, "ii", 'i', 32, pp_thunk_validate_and_call, 'g' };
