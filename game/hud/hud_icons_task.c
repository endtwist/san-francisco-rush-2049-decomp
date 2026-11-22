/*
 * hud_icons_task — per-frame HUD task of the race states.
 *
 * When the game state has bit 0x200000 or 0x400000: advances the icon spin angle (hud_icon_angle) by hud_icons.spin_rate times the frame time
 * unless the walker is disabled (walk_disable), runs hud_coin_icons_draw for race kinds 0 to 4, and runs the function at 0x80391B00 for kinds 6 and 4.
 *
 * ROM: 0x800B7FF8 (208 bytes)
 * Native: the state word, the spin angle and the rate are the native globals; hud_coin_icons_draw is called directly, b_80391B00_battle_icons (the battle
 * icon drawing of the battle overlay, which runs on the mirror and takes its caller's stack frame) is called directly with a frame of its size.
 *
 * dc-direct: 0x80391B00=battle/battle_adapters.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void b_80391B00_battle_icons(u32 sp);   /* battle/src/battle_hud2.c: the battle icon drawing of the battle overlay */
s32 pp_hud_coin_icons_draw(s32 arg0);
void pp_hud_icons_task(void);

void pp_hud_icons_task(void)
{
    if ((s32)gstate == -1 || !((gstate & 0x200000) || (gstate & 0x400000))) {
        return;
    }
    if (!walk_disable) {
        hud_icon_angle = hud_icon_angle + hud_icons.spin_rate * tick_dt;
    }
    if (game_mode >= 0 && game_mode <= 4) {
        pp_hud_coin_icons_draw(0);
    }
    if (game_mode == 6 || game_mode == 4) {
        PP_FRAME(frame, 0x150);   /* the battle overlay's own frame (stack-resident locals), as its entry gives it */
        b_80391B00_battle_icons(frame);
    }
}

PPRet pp_thunk_hud_icons_task(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hud_icons_task();
    return r;
}
const PPPortInfo pp_info_hud_icons_task = { "hud_icons_task", 0x800B7FF8u, "", 'v', 32, pp_thunk_hud_icons_task, 'g' };
