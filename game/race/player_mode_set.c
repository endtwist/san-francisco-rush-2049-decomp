/*
 * player_mode_set — sets one player's mode byte.
 *
 * Writes the mode byte at 0x80149B74 for player 0 to 3. Player -1 sets all four.
 * Other indexes do nothing.
 *
 * ROM: 0x800C84C0 (60 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_player_mode_set(s32 player, s32 value);

void pp_player_mode_set(s32 player, s32 value)
{
    {
        s32 i;
        if (player == -1)
            {
                for (i = 0; i < 4; i++)
                    {
                        ST(stick_dpad, i, enabled, (s8)value);
                    }
            }
        else
            if (player < 4)
                {
                    ST(stick_dpad, player, enabled, (s8)value);
                }
    }
}

PPRet pp_thunk_player_mode_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_mode_set((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_player_mode_set = { "player_mode_set", 0x800C84C0u, "ii", 'v', 32, pp_thunk_player_mode_set, 'g' };
