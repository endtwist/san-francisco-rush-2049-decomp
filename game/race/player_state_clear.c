/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : player_state_clear
 *   ROM addr : 0x800D588C   size: 56 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/player_state_clear.c (byte-matched; lock src/blob/player_state_clear.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/player_state_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_player_state_clear(void);

/* player_state_clear @ 0x800D588C: mechanically ported by port.py */
void pp_player_state_clear(void)
{
    {
        s32 handle;
        (handle = (s32)(pp_ld_s32(0x801541A4u)));
        if ((handle != 0))
            {
                pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(handle)));
                pp_st_s32(0x801541A4u, 0);
            }
    }
}

PPRet pp_thunk_player_state_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_state_clear();
    return r;
}
const PPPortInfo pp_info_player_state_clear = { "player_state_clear", 0x800D588Cu, "", 'v', 32, pp_thunk_player_state_clear, 'g' };
