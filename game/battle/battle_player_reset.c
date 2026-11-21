/*
 * battle_player_reset — resets one player's battle state (battle overlay, image B).
 *
 * The player's status flags and the bytes +0x3A0 / +0x3A2 / +0x3A4 are cleared, the held weapon becomes 8 (none) with ammo -1, the HUD marker
 * state of the player becomes 9, the centre marker handle and frame of its HUD record become -1 / 255 with the timer 0, and the five lock-on
 * handles of its lock record are cleared to -1 with the flash time 0. player is a halfword.
 *
 * ROM: 0x8038CA24 (236 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void battle_player_reset(s32 player);

void battle_player_reset(s32 player)
{
    s32 p = (s16)player;
    CarData *car = &NAT_AT(game_car, p);
    BattleHud *hud = &NAT_AT(battle_hud, p);
    BattleLock *lock = &NAT_AT(battle_lock, p);
    s32 k;

    car->pl_flags = 0;
    car->pl_3a2 = 0;
    car->pl_3a0 = 0;
    car->pl_3a4 = 0;
    car->pl_weapon = 8;
    car->pl_ammo = -1;
    NAT_AT(battle_ovl_hud_marker_state, p).weapon_kind = 9;
    hud->centre = -1;
    hud->unk_138 = 0xFF;
    hud->timer = 0.0f;
    lock->flash = 0.0f;
    for (k = 0; k < 5; k++)
        lock->handle[k] = -1;
}

PPRet pp_thunk_battle_player_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    battle_player_reset((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_battle_player_reset = { "battle_player_reset", 0x8038CA24u, "i", 'v', 32, pp_thunk_battle_player_reset, 'h' };
