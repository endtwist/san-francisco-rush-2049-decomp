/*
 * object_hit -- the hit handler dispatch of the level objects.
 *
 * ObjectModel.callback is an ObjectHitFn: one of the nine object_hit_* handlers below (race/race_car_object_hit_test.c), which the model's
 * callback rows name for the original's nine handler entries.
 *
 * ROM: none (declaration)
 */
#ifndef OBJECT_HIT_H
#define OBJECT_HIT_H
#include "native/types.h"

void object_hit_handler(ObjectHitFn callback, Target *obj);   /* race/race_car_object_hit_test.c */
void object_hit_anim_object_start(void *object);              /* ROM: 0x800C1604 anim_object_start */
void object_hit_target_pickup_collect(void *object);          /* ROM: 0x8010DF90 target_pickup_collect */
void object_hit_target_visual_start(void *object);            /* ROM: 0x8010E72C target_visual_start */
void object_hit_target_knockdown_start(void *object);         /* ROM: 0x8010D9CC target_knockdown_start */
void object_hit_mines_object_hit(void *object);               /* ROM: 0x8010DCFC mines_object_hit */
void object_hit_target_hit_stationary_start(void *object);    /* ROM: 0x8010DAF8 target_hit_stationary_start */
void object_hit_target_hit_turn_start(void *object);          /* ROM: 0x8010DBB8 target_hit_turn_start */
void object_hit_battle_pickup_handler(void *object);          /* ROM: 0x8010D3C0 battle_pickup_handler */
void object_hit_battle_mine_trigger(void *object);            /* ROM: 0x8010C7F4 battle_mine_trigger */

#endif
