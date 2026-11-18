/*
 * hud_obj_pool_init — resets the HUD object pool.
 *
 * Fills the pointer pool blit_pool with the 200 HUD element objects (blits[0..199]) and zeroes the active count of the pool and the
 * flag word game_state_flags.
 *
 * ROM: 0x800A5488 (116 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void hud_obj_pool_init(void);

void hud_obj_pool_init(void)
{
    s32 i;

    for (i = 0; i < 200; i++)
        blit_pool[i].blit = &blits[i];
    hud.blit_active_count = 0;
    game_state_flags = 0;
}

PPRet pp_thunk_hud_obj_pool_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    hud_obj_pool_init();
    return r;
}
const PPPortInfo pp_info_hud_obj_pool_init = { "hud_obj_pool_init", 0x800A5488u, "", 'v', 32, pp_thunk_hud_obj_pool_init, 'g' };
