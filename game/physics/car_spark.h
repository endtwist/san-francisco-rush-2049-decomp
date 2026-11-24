/*
 * car_spark.h -- the car flicker effect shared by the spark slot callbacks.
 *
 * ROM: none (C header)
 */
#ifndef GC_CAR_SPARK_H
#define GC_CAR_SPARK_H
#include "native/types.h"

/* shows, moves and steps the flicker model of a car effect slot; `on` keeps it lit, `update` enables the slot, id picks the model, (dx, dy, dz) is the direction */
void pp_car_spark_update(CarSlot *slot, s32 on, s32 id, f32 dx, f32 dy, f32 dz, s16 update);
#endif
