/*
 * set_next_game_state — requests a game state change.
 *
 * Stores its argument into the requested-state word gstate_next (0x801174B8); the state
 * change code (playgame_state_change) acts on it at the next frame.
 *
 * ROM: 0x800B5570 (12 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_set_next_game_state(s32 arg0);

/* set_next_game_state @ 0x800B5570 */
void pp_set_next_game_state(s32 arg0)
{
    gstate_next = arg0;
}

PPRet pp_thunk_set_next_game_state(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_set_next_game_state((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_set_next_game_state = { "set_next_game_state", 0x800B5570u, "i", 'v', 32, pp_thunk_set_next_game_state, 'g' };
