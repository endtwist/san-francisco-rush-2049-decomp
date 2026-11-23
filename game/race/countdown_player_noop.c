/*
 * countdown_player_noop — pre-GO per-player hook with an empty body.
 *
 * Loops over the local players (num_humans, 0x8014A108) and does nothing in the
 * loop. It is kept as a vestigial hook so the call sequence matches the ROM; it
 * has no effect on game state.
 *
 * ROM: 0x800FBE30 (48 bytes)
 */
#include "native/types.h"

void pp_countdown_player_noop(void);

void pp_countdown_player_noop(void)
{
    s16 i;
    for (i = 0; i < num_humans; i++) {
    }
}
