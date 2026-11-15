/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pointer_offset_wrapper
 *   ROM addr : 0x8008AD48   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/pointer_offset_wrapper.c (byte-matched; lock src/blob/pointer_offset_wrapper.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/pointer_offset_wrapper.c (see docs/058). */
#include "pp_rt.h"

void pp_pointer_offset_wrapper(s32 arg0, s32 arg1);

/* pointer_offset_wrapper @ 0x8008AD48: mechanically ported by port.py */
void pp_pointer_offset_wrapper(s32 arg0, s32 arg1)
{
    {
        ((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)(((u32)((arg0 + 4))))), pp_ai((u32)(((u32)((arg1 + 4)))))));
    }
}

PPRet pp_thunk_pointer_offset_wrapper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pointer_offset_wrapper((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pointer_offset_wrapper = { "pointer_offset_wrapper", 0x8008AD48u, "ii", 'v', 32, pp_thunk_pointer_offset_wrapper, 'g' };
