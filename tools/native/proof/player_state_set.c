/*
 * player_state_set -- sets one player's state byte (native version, scratch proof of tools/native/diffcheck).
 *
 * Writes the state byte of player 0 to 3. Player -1 sets all four. Other indexes do nothing.
 *
 * ROM: 0x800C9158 (60 bytes)
 */
#include "pp_rt.h"
#include "native/native_state.h"

void player_state_set(s32 player, s32 value);

void player_state_set(s32 player, s32 value)
{
    s32 i;
    if (player == -1) {
        for (i = 0; i < 4; i++) {
            n_or_enable[i].enabled = (s8)value;
        }
    } else if (player < 4) {
        n_or_enable[player].enabled = (s8)value;
    }
}

PPRet pp_thunk_player_state_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    player_state_set((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_player_state_set = { "player_state_set", 0x800C9158u, "ii", 'v', 32, pp_thunk_player_state_set, 'g' };
