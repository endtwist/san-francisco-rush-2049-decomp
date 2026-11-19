/*
 * controller_and_player_input_clear — clears the per-player input state.
 *
 * Calls controller_input_state_clear, then for each player (count num_humans) zeroes the edge, current and repeat
 * words and the two stick floats of the player's input record.
 *
 * ROM: 0x800B6138 (112 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

#undef controller_and_player_input_clear /* rom_calls.h: the registry call macro of this function */

void controller_and_player_input_clear(void);

void controller_and_player_input_clear(void)
{
    s32 i;

    controller_input_state_clear();
    for (i = 0; i < num_humans; i++) {
        PlayerRec *p = &players[nat_idx(i, 4)];

        p->cur = 0;
        p->edge = 0;
        p->repeat = 0;
        p->sx = 0.0f;
        p->sy = 0.0f;
    }
}

PPRet pp_thunk_controller_and_player_input_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    controller_and_player_input_clear();
    return r;
}
const PPPortInfo pp_info_controller_and_player_input_clear = { "controller_and_player_input_clear", 0x800B6138u, "", 'v', 32, pp_thunk_controller_and_player_input_clear, 'g' };
