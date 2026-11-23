/*
 * player_mode_set — sets one player's mode byte.
 *
 * Writes the mode byte of stick_dpad[] for player 0 to 3. Player -1 sets all four.
 * A player of 4 or more does nothing. The original tests only the upper bound
 * (signed), so any other negative player wrote a byte below the table; that is a
 * fault here (an index outside the table).
 *
 * ROM: 0x800C84C0 (60 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "race/native_bound.h"

void pp_player_mode_set(s32 player, s32 value);

void pp_player_mode_set(s32 player, s32 value)
{
    s32 i;
    if (player == -1) {
        for (i = 0; i < 4; i++)
            stick_dpad[nb_idx(i, 4)].enabled = (s8)value;
    } else if (player < 4) {
        stick_dpad[nb_idx(player, 4)].enabled = (s8)value;
    }
}

PPRet pp_thunk_player_mode_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_player_mode_set((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_player_mode_set = { "player_mode_set", 0x800C84C0u, "ii", 'v', 32, pp_thunk_player_mode_set, 'g' };
