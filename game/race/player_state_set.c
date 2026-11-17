/*
 * player_state_set — sets one player's state byte.
 *
 * Writes the state byte at 0x80149B64 for player 0 to 3. Player -1 sets all four.
 * Other indexes do nothing.
 *
 * ROM: 0x800C9158 (60 bytes)
 */
#include "pp_rt.h"

void pp_player_state_set(s32 player, s32 value);

void pp_player_state_set(s32 player, s32 value)
{
    {
        s32 i;
        if (player == -1)
            {
                for (i = 0; i < 4; i++)
                    {
                        pp_st_s8(0x80149B64u + (u32)i * 1u, (s8)value);
                    }
            }
        else
            if (player < 4)
                {
                    pp_st_s8(0x80149B64u + (u32)player * 1u, (s8)value);
                }
    }
}

PPRet pp_thunk_player_state_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_state_set((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_player_state_set = { "player_state_set", 0x800C9158u, "ii", 'v', 32, pp_thunk_player_state_set, 'g' };
