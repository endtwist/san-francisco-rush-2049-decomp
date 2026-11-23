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
}
