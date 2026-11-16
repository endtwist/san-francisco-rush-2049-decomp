/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : controller_rumble_thunk
 *   ROM addr : 0x8008AA20   size: 32 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/controller_rumble_thunk.c (byte-matched; lock src/blob/controller_rumble_thunk.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/controller_rumble_thunk.c (see docs/058). */
#include "pp_rt.h"

void pp_controller_rumble_thunk(void);

/* controller_rumble_thunk @ 0x8008AA20: mechanically ported by port.py */
void pp_controller_rumble_thunk(void)
{
    {
        ((s32)pp_call_i(0x800205E4u, "", "func_800205e4", 0));
    }
}

PPRet pp_thunk_controller_rumble_thunk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_rumble_thunk();
    return r;
}
const PPPortInfo pp_info_controller_rumble_thunk = { "controller_rumble_thunk", 0x8008AA20u, "", 'v', 32, pp_thunk_controller_rumble_thunk, 'g' };
