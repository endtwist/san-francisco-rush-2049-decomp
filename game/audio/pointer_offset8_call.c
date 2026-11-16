/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pointer_offset8_call
 *   ROM addr : 0x800986B0   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/pointer_offset8_call.c (byte-matched; lock src/blob/pointer_offset8_call.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/pointer_offset8_call.c (see docs/058). */
#include "pp_rt.h"

void pp_pointer_offset8_call(u32 arg0, u32 arg1);

/* pointer_offset8_call @ 0x800986B0: mechanically ported by port.py */
void pp_pointer_offset8_call(u32 arg0, u32 arg1)
{
    {
        pp_call_v(0x80098620u, "iii", "camera_update_b", 3, pp_ai((u32)(arg0)), pp_ai((u32)(((u32)(((u32)(((u32)(arg0))) + (u32)(8) * 1u))))), pp_ai((u32)(arg1)));
    }
}

PPRet pp_thunk_pointer_offset8_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pointer_offset8_call((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pointer_offset8_call = { "pointer_offset8_call", 0x800986B0u, "ii", 'v', 32, pp_thunk_pointer_offset8_call, 'g' };
