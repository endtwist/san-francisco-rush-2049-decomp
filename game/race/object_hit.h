/*
 * object_hit -- the hit handler dispatch of the level objects.
 *
 * An address outside the set is a fault.
 *
 * ROM: none (declaration)
 */
#ifndef OBJECT_HIT_H
#define OBJECT_HIT_H
#include "native/types.h"

void object_hit_handler(u32 callback, Target *obj);   /* race/race_car_object_hit_test.c */

#endif
