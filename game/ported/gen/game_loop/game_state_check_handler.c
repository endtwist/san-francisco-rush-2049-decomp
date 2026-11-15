/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : game_state_check_handler
 *   ROM addr : 0x800FBBFC   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/game_state_check_handler.c (byte-matched; lock src/blob/game_state_check_handler.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/game_state_check_handler.c (see docs/058). */
#include "pp_rt.h"

void pp_game_state_check_handler(s32 arg0, s32 arg1);

/* game_state_check_handler @ 0x800FBBFC: mechanically ported by port.py */
void pp_game_state_check_handler(s32 arg0, s32 arg1)
{
    {
        if (arg0)
            {
            }
        if ((((s32)pp_call_i(0x8000BE50u, "ii", "osPfsReAllocate", 2, pp_ai((u32)(((u32)(0)))), pp_ai((u32)(arg1)))) == 7))
            {
                pp_call_v(0x800C9AE0u, "", "game_mode_handler", 0);
            }
    }
}

PPRet pp_thunk_game_state_check_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_state_check_handler((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_game_state_check_handler = { "game_state_check_handler", 0x800FBBFCu, "ii", 'v', 32, pp_thunk_game_state_check_handler, 'g' };
