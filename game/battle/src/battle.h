/*
 * battle — shared declarations of the battle mode and the runtime image B (the race HUD, stunts and battle weapons: the battle overlay).
 *
 * All state is native (native/types.h): the players are CarData records of game_car[], their cars Car records of cars[], the projectiles WeaponRec
 * records of weapon_recs (a pool, weapon_pool), the effects FxNode / Particle / TrailSeg / DecalNode / Casing records of their pools, the HUD HudIcon
 * / StuntIcon records. Names are descriptive, since no original source exists for image B.
 *
 * ROM: none (C helper)
 */
#ifndef BATTLE_H
#define BATTLE_H
#include <math.h>
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/array_bounds.h"
#include "native/host.h"
#include "native/level_obj.h"
#include "battle_calls.h"

/* the weapon kinds of WeaponRec.kind / CarData.pl_weapon */
enum { WEAPON_NONE = 8 };

/* the count of player records in play (the s16 the overlay re-reads every iteration) */
#define BATTLE_PLAYERS (track_state_block.nslots)

/* the player records are game_car[], their cars cars[]; an index outside is a fault */
#define BATTLE_PLAYER(i) (&ARRAY_AT(game_car, (i)))
#define BATTLE_CAR(i) (&ARRAY_AT(cars, (i)))

/* ---- battle_core.c */
void battle_fx_pools_init(void);
FxNode *battle_fx_create(s32 res_index, s32 parent, s32 flags, s32 no_transform);
void battle_radial_damage(const f32 *origin, const f32 *endpoint, s32 source_player, f32 radius_sq, s32 magnitude);
void battle_wrec_release_fx(WeaponRec *rec);
void battle_counter_inc(void);
void battle_counter_clear(void);
void battle_hit_event(s32 a, s32 b, s32 c);
void battle_scorch_reset(void);
void battle_hud_release(s32 player);
void battle_lock_release(s32 player);
void battle_init(void);
u32 battle_owner_color(const CarData *pl);
void battle_hud_teardown(void);
/* battle_apply_damage.c, battle_player_reset.c, battle_hud_attach.c, battle_scorch_place.c */
void battle_apply_damage(CarData *source, CarData *target, s32 amount);
void battle_player_reset(s32 player);
void battle_hud_attach(s32 player);
void battle_scorch_place(const f32 *pos, s32 car);
/* ---- battle_weapons.c */
Particle *battle_spawn_particle(s32 type, const f32 *pos);
void battle_place_object(WeaponRec *rec, s32 mode);
void battle_sonic_ring(WeaponRec *rec);
CarData *battle_sweep_hit(WeaponRec *rec, const f32 *prev);
void battle_homing_steer(WeaponRec *rec);
void battle_auto_aim(CarData *pl);
void battle_status_fx(CarData *pl, Car *car, s32 car_index);
void battle_smoke_trails(void);
/* ---- battle_update.c */
void battle_weapons_update(void);
void battle_frame(void);
/* ---- battle_main.c (the pickup and mine handlers of the main image, the pickup respawn of the overlay) */
void battle_pickup_handler(LevelObject *obj);
void battle_mine_trigger(LevelObject *obj);
void battle_health_respawn(void);
void battle_shield_respawn(void);
void battle_pickups_frame(void);
void battle_pickup_setup(s32 keep_array);
/* ---- battle_main2.c */
void battle_bomb(EffectNode *entity, s32 event);
/* ---- battle_rules.c */
void battle_score_add(s32 a, s32 b, s32 c);
void battle_kill_credit(s32 a, s32 b, s32 c);
/* ---- battle_hud.c, battle_hud2.c, battle_hud3.c */
s32 battle_ammo_hud(void);
void battle_hud_setup(void);
s32 battle_scoreboard_hud(void);
s32 battle_healthbar(Blit *obj);
s32 battle_status_icons(void);
s32 battle_weapon_icons(void);
void battle_icons(void);
s32 battle_stunt_hud(void);
void battle_player_hud(CarSlot *rec, s32 alive);

/* The polygon record a trail segment (TrailSeg.prim) or a wall decal (DecalNode.prim) keeps: the original keeps prim_alloc's result, the record's
 * address (0 when all 200 records are in use), and tests it against 0; the native prim_alloc returns the record's index (-1: none). */
static inline PolyRecord *battle_poly_record(s32 index)
{
    return index >= 0 ? &ARRAY_AT(poly_records, index) : NULL;
}

/* the index of a kept record, for poly_record_set / poly_record_free */
static inline s32 battle_poly_index(const PolyRecord *rec, const char *what)
{
    if (rec == NULL)
        pp_fault(what, 0);
    return (s32)(rec - poly_records);
}
#endif
