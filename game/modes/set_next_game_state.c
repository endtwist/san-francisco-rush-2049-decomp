/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : set_next_game_state
 *   ROM addr : 0x800B5570   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800B5570.c (byte-matched; lock src/blob/func_800B5570.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/modes/set_next_game_state.c (see docs/058). */
#include "pp_rt.h"

void pp_set_next_game_state(s32 arg0);

/* set_next_game_state @ 0x800B5570: mechanically ported by port.py */
void pp_set_next_game_state(s32 arg0)
{
    {
        pp_st_s32(0x801174B8u, arg0);
    }
}

PPRet pp_thunk_set_next_game_state(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_set_next_game_state((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_set_next_game_state = { "set_next_game_state", 0x800B5570u, "i", 'v', 32, pp_thunk_set_next_game_state, 'g' };
