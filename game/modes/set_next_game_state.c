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
#include "modes/modes.h"

void pp_set_next_game_state(s32 arg0);

/* set_next_game_state @ 0x800B5570 */
void pp_set_next_game_state(s32 arg0)
{
    gstate_next = arg0;
}
