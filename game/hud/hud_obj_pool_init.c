/*
 * hud_obj_pool_init — resets the HUD object pool.
 *
 * Fills the pointer pool blit_pool with the 200 HUD element objects (blits[0..199]) and zeroes the active count of the pool and the flag word
 * game_state_flags.
 *
 * ROM: 0x800A5488 (116 bytes)
 */
#include "native/types.h"

void hud_obj_pool_init(void);

void hud_obj_pool_init(void)
{
    s32 i;

    for (i = 0; i < 200; i++)
        blit_pool[i].blit = &blits[i];
    hud.blit_active_count = 0;
    game_state_flags = 0;
}
