/*
 * object_hit -- the hit handler dispatch of the level objects.
 *
 * ObjectModel.callback holds the ROM address of one of the nine handlers of the static set (native/nat_dispatch.h,
 * NAT_OBJECT_HIT_TARGETS); object_hit_handler runs that handler on the object. An address outside the set is a fault.
 *
 * ROM: none (declaration)
 */
#ifndef OBJECT_HIT_H
#define OBJECT_HIT_H
#include "native/types.h"

void object_hit_handler(u32 callback, Target *obj);   /* race/race_car_object_hit_test.c */

#endif
