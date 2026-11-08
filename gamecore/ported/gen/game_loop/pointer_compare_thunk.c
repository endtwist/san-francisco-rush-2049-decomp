/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pointer_compare_thunk
 *   ROM addr : 0x8009508C   size: 32 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/pointer_compare_thunk.c (byte-matched; lock src/blob/pointer_compare_thunk.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/pointer_compare_thunk.c (see docs/058). */
#include "pp_rt.h"

void pp_pointer_compare_thunk(u32 arg0, u32 arg1);

/* pointer_compare_thunk @ 0x8009508C: mechanically ported by port.py */
void pp_pointer_compare_thunk(u32 arg0, u32 arg1)
{
    {
        ((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)(arg0)), pp_ai((u32)(arg1))));
    }
}

PPRet pp_thunk_pointer_compare_thunk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pointer_compare_thunk((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pointer_compare_thunk = { "pointer_compare_thunk", 0x8009508Cu, "ii", 'v', 32, pp_thunk_pointer_compare_thunk, 'g' };
