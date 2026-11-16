/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : player_state_set
 *   ROM addr : 0x800C9158   size: 60 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/controller_poll/group.c (byte-matched; lock src/blob/groups/controller_poll/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/player_state_set.c (see docs/058). */
#include "pp_rt.h"

void pp_player_state_set(s32 player, s32 value);

/* player_state_set @ 0x800C9158: mechanically ported by port.py */
void pp_player_state_set(s32 player, s32 value)
{
    {
        s32 i;
        if ((player == (-1)))
            {
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        pp_st_s8((0x80149B64u + (u32)(i) * 1u), ((s8)(value)));
                    }
            }
        else
            if ((player < 4))
                {
                    pp_st_s8((0x80149B64u + (u32)(player) * 1u), ((s8)(value)));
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
