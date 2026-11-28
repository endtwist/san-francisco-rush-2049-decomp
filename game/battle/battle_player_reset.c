/*
 * battle_player_reset — resets one player's battle state (battle overlay, image B).
 *
 * The player's status flags and the three counters pl_fire_flash, pl_armour_state and pl_held_mine_state are cleared, the held weapon becomes 8 (none) with ammo -1, the HUD marker
 * state of the player becomes 9, the centre marker handle and frame of its HUD record become -1 / 255 with the timer 0, and the five lock-on
 * handles of its lock record are cleared to -1 with the flash time 0. player is a halfword.
 *
 * ROM: 0x8038CA24 (236 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

void battle_player_reset(s32 player);

void battle_player_reset(s32 player)
{
    s32 p = (s16)player;
    CarData *car = &ARRAY_AT(game_car, p);
    BattleHud *hud = &ARRAY_AT(battle_hud, p);
    BattleLock *lock = &ARRAY_AT(battle_lock, p);
    s32 k;

    car->pl_flags = 0;
    car->pl_armour_state = 0;
    car->pl_fire_flash = 0;
    car->pl_held_mine_state = 0;
    car->pl_weapon = 8;
    car->pl_ammo = -1;
    ARRAY_AT(battle_ovl_hud_marker_state, p).weapon_kind = 9;
    hud->centre = -1;
    hud->step = -1;
    hud->timer = 0.0f;
    lock->flash = 0.0f;
    for (k = 0; k < 5; k++)
        lock->handle[k] = -1;
}
