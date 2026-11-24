/*
 * player_state_set — sets one player's state byte.
 *
 * Writes the state byte of or_enable[] for player 0 to 3. Player -1 sets all four.
 * A player of 4 or more does nothing. The original tests only the upper bound
 * (signed), so any other negative player wrote a byte below the table; that is a
 * fault here (an index outside the table).
 *
 * ROM: 0x800C9158 (60 bytes)
 */
#include "native/types.h"
#include "race/native_bound.h"

void pp_player_state_set(s32 player, s32 value);

void pp_player_state_set(s32 player, s32 value)
{
    s32 i;
    if (player == -1) {
        for (i = 0; i < 4; i++)
            or_enable[nb_idx(i, 4)].enabled = (s8)value;
    } else if (player < 4) {
        or_enable[nb_idx(player, 4)].enabled = (s8)value;
    }
}
