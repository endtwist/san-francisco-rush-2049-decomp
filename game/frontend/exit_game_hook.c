/*
 * exit_game_hook — empty function.
 *
 * The ROM body is `jr ra; nop`. The main menu's EXIT GAME item calls it after posting its sound commands.
 *
 * ROM: 0x800EE7AC (8 bytes)
 */
#include "pp_rt.h"

void pp_exit_game_hook(void);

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
