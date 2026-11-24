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
#include "native/types.h"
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
