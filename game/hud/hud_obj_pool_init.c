/*
 * hud_obj_pool_init — resets the HUD object pool.
 *
 * Fills the pointer pool 0x80149450 with the 200 HUD element objects (0x80146210 + 64 * i) and zeroes the active count 0x80149788 and 0x801146E8.
 *
 * ROM: 0x800A5488 (116 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hud_obj_pool_init(void);

void pp_hud_obj_pool_init(void)
{
    {
        s32 i;
        for (i = 0; i < 200; i++)
            {
                pp_st_s32(0x80149450u + (u32)i * 4u, (s32)(0x80146210u + (u32)(i << 6) * 1u));
            }
        ST(g_hud.blit_active_count, 0);
        pp_st_s32(0x801146E8u, 0);
    }
}

PPRet pp_thunk_hud_obj_pool_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hud_obj_pool_init();
    return r;
}
const PPPortInfo pp_info_hud_obj_pool_init = { "hud_obj_pool_init", 0x800A5488u, "", 'v', 32, pp_thunk_hud_obj_pool_init, 'g' };
