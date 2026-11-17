/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : countdown_player_noop
 *   ROM addr : 0x800FBE30   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FBE30.c (byte-matched; lock src/blob/func_800FBE30.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/countdown_player_noop.c (see docs/058). */
#include "pp_rt.h"

void pp_countdown_player_noop(void);

/* countdown_player_noop @ 0x800FBE30: mechanically ported by port.py */
void pp_countdown_player_noop(void)
{
    {
        s16 i;
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
            }
    }
}

PPRet pp_thunk_countdown_player_noop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_countdown_player_noop();
    return r;
}
const PPPortInfo pp_info_countdown_player_noop = { "countdown_player_noop", 0x800FBE30u, "", 'v', 32, pp_thunk_countdown_player_noop, 'g' };
