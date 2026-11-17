/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : exit_game_hook
 *   ROM addr : 0x800EE7AC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800EE7AC.c (byte-matched; lock src/blob/func_800EE7AC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/exit_game_hook.c (see docs/058). */
#include "pp_rt.h"

void pp_exit_game_hook(void);

/* exit_game_hook @ 0x800EE7AC: mechanically ported by port.py */
void pp_exit_game_hook(void)
{
    {
    }
}

PPRet pp_thunk_exit_game_hook(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_exit_game_hook();
    return r;
}
const PPPortInfo pp_info_exit_game_hook = { "exit_game_hook", 0x800EE7ACu, "", 'v', 32, pp_thunk_exit_game_hook, 'g' };
