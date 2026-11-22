/*
 * battle_apply_damage — damage from one player's car to another's (battle overlay, image B).
 *
 * Ignored when the target's car is already dead (Car.enabled non-zero here: the byte the explosion code tests as "not enabled"), when it is the
 * source's own car, or when both cars are on the same team. With the armour flag (target status bit 4) the damage is scaled by 0.2f and
 * truncated. The amount is stored as the last hit, subtracted from the health (a halfword, wrapped before the test) and, when the health is
 * not above 0, the health becomes 0, the kill is credited (battle_kill_credit(source car, target car, 1)) and the target's car is marked dead.
 *
 * Native: the two players are CarData records of game_car[], the cars Car records of cars[], the team of a car one byte of team_table.
 *
 * ROM: 0x8038D3A4 (244 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void battle_apply_damage(CarData *source, CarData *target, s32 amount);
void m_800C55E4_kill_credit(s32 a, s32 b, s32 c);   /* battle/src/battle_rules.c: the kill credit (battle_kill_credit) */

void battle_apply_damage(CarData *source, CarData *target, s32 amount)
{
    s32 target_car = target->pl_car;
    s32 source_car;

    if (NAT_AT(cars, target_car).enabled != 0)
        return;
    source_car = source->pl_car;
    if (source_car == target_car)
        return;
    if (NAT_AT(team_table, target_car) == NAT_AT(team_table, source_car))
        return;
    if (target->pl_flags & 4u)
        amount = (s32)((f32)amount * 0.2f);
    target->pl_last_hit = (s16)amount;
    target->pl_health = (s16)(target->pl_health - amount);
    if (target->pl_health > 0)
        return;
    target->pl_health = 0;
    m_800C55E4_kill_credit(source->pl_car, target->pl_car, 1);
    NAT_AT(cars, target->pl_car).enabled = 1;
}

PPRet pp_thunk_battle_apply_damage(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    battle_apply_damage((CarData *)nat_ptr(a[0].v.i), (CarData *)nat_ptr(a[1].v.i), (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_battle_apply_damage = { "battle_apply_damage", 0x8038D3A4u, "iii", 'v', 32, pp_thunk_battle_apply_damage, 'h' };
