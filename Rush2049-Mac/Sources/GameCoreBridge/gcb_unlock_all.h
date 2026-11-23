/* gcb_unlock_all.h — optional extra "Unlock all" (NEW, NOT original behaviour, off by default; references/unlocks-and-cheats.md).
 *
 * Header-only, so the app bridge (gcb.c: gcb_set_unlock_all_option) and the headless runner
 * (tools/playable/run --unlock-all) run the same code. Include after pp_rt.h. The state is read and written through the typed bridge (native/nat_bridge.h).
 *
 * It uses the game's own mechanism, the one the developer-name backdoor uses (references/unlocks-and-cheats.md: the
 * profile loader 0x800CCEFC sets the CHEATS screen's ALL CARS / ALL TRACKS / ALL PARTS switches). The
 * three switches are the s16 cheat mirrors 0x801164C0 / 0x801164C2 / 0x801164C4 (CHEATS items 14-16),
 * read only by the game's unlock recompute 0x800F2A28 (unl_recompute), which rebuilds every per-player
 * unlock array (tracks, cars, circuits, parts) from the profile and these switches. They live outside
 * the 0x810-byte player profile and are never written to the Controller Pak; the defaults init
 * 0x800DE45C zeroes them.
 *
 * What it does, from the game-loop entry 0x800FD464 (once per game frame, between frames; the port
 * dispatch's reach hook):
 *   1. any of the three switches not 1 (power-on, after the defaults init, or turned OFF on the CHEATS
 *      screen) -> all three = 1, and a recompute is owed;
 *   2. on every entry to the MAIN MENU (state 0x801174B4 == 0x10) a recompute is owed too;
 *   3. an owed recompute runs in a front-end menu state (MAIN MENU, PLAYERS, SELECT MODE, SELECT TRACK,
 *      car select, CHEATS: never in a race or the results flow) when every active player's profile
 *      handle chain points into RDRAM: the game's own 0x800F2A28 (nat_bridge_unlock_recompute, a direct call).
 *   The game also runs 0x800F2A28 itself when the PLAYERS screen is left (game/boot/boot_players.c)
 *   and after every race (results flow 0x800F5F90), with the switches already on.
 * Not set: the CHEATS menu switch 0x801164A1 and 0x801148E4 (the backdoor's "do not save the ghost"
 * flag, read by the results flow 0x800F64D4): saving stays exactly as without the option. */
#ifndef GCB_UNLOCK_ALL_H
#define GCB_UNLOCK_ALL_H

#include "native/nat_bridge.h"

#define GCB_UA_GAME_LOOP  0x800FD464u   /* game_loop: entered once per game frame (the port the reach hook sees) */

static volatile int gcb_ua_on;          /* the option */
static int gcb_ua_busy, gcb_ua_owed;
static uint32_t gcb_ua_last_state = 0xFFFFFFFFu;
static long gcb_ua_applied, gcb_ua_recomputes;

static int gcb_ua_menu_state(uint32_t st)
{
    return st == 0x10u || st == 0x20u || st == 0x40u || st == 0x80u || st == 0x100u || st == 0x2000u;
}

/* call from the port dispatch's reach hook (pp_port_reach_hook) for every port reached */
static void gcb_ua_reach(const PPPortInfo *p)
{
    if (!gcb_ua_on || gcb_ua_busy || !p || p->addr != GCB_UA_GAME_LOOP) return;
    uint32_t st = nat_bridge_game_state();
    if (st == 0xFFFFFFFFu) return;   /* the game thread has not run yet (static value, references/input-and-controls.md) */
    if (nat_bridge_unlock_switches_apply()) {
        gcb_ua_applied++;
        gcb_ua_owed = 1;
    }
    if (st == 0x10u && gcb_ua_last_state != 0x10u) gcb_ua_owed = 1;
    gcb_ua_last_state = st;
    if (gcb_ua_owed && gcb_ua_menu_state(st) && nat_bridge_unlock_players_ready()) {
        gcb_ua_busy = 1;
        nat_bridge_unlock_recompute();
        gcb_ua_busy = 0;
        gcb_ua_owed = 0;
        gcb_ua_recomputes++;
    }
}

#endif
