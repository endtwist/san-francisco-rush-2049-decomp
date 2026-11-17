/*
 * hud_icons_task — per-frame HUD task of the race states.
 *
 * When the game state has bit 0x200000 or 0x400000: advances the icon spin angle 0x80116178 by 0x80123DE0 times the frame time unless the
 * walker is disabled (0x801170FC), runs hud_coin_icons_draw for race kinds 0 to 4, and runs the function at 0x80391B00 for kinds 6 and 4.
 *
 * ROM: 0x800B7FF8 (208 bytes)
 */
#include "pp_rt.h"

void pp_hud_icons_task(void);

void pp_hud_icons_task(void)
{
    {
        if (pp_ld_s32(0x801174B4u) != -1 && ((pp_ld_s32(0x801174B4u) & 2097152) || (pp_ld_s32(0x801174B4u) & 4194304)))
            {
                if (!pp_ld_s32(0x801170FCu))
                    pp_st_f32(0x80116178u, pp_ld_f32(0x80116178u) + pp_ld_f32(0x80123DE0u) * pp_ld_f32(0x8002EB94u));
                if (pp_ld_s32(0x8014A110u) == 0 || pp_ld_s32(0x8014A110u) == 1 || pp_ld_s32(0x8014A110u) == 2 || pp_ld_s32(0x8014A110u) == 3 || pp_ld_s32(0x8014A110u) == 4)
                    pp_call_v(0x800B7A40u, "i", "hud_coin_icons_draw", 1, pp_ai(0));
                if (pp_ld_s32(0x8014A110u) == 6 || pp_ld_s32(0x8014A110u) == 4)
                    pp_call_v(0x80391B00u, "", "func_80391B00", 0);
            }
    }
}

PPRet pp_thunk_hud_icons_task(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hud_icons_task();
    return r;
}
const PPPortInfo pp_info_hud_icons_task = { "hud_icons_task", 0x800B7FF8u, "", 'v', 32, pp_thunk_hud_icons_task, 'g' };
