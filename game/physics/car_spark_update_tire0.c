/*
 * car_spark_update_tire0 -- updates the flicker effect of tyre 0 from the speed and a car flag.
 *
 * Slot callback installed by car_part_slots_init, called with the slot and an enable halfword. The effect is flagged on when the car's speed is at least
 * 21 and bit 0x80 of the car record's flags is set. It then calls car_spark_update with effect id 194 at the tyre's position (x + k_spark.tire0_x_offset,
 * y lifted by twice the tyre radius). The flicker animation is described in car_spark_update.c.
 *
 * ROM: 0x8008BB8C
 */
#include "physics/car_spark.h"
#include "native/array_bounds.h"

void pp_car_spark_update_tire0(CarSlot *slot, s16 enable);

void pp_car_spark_update_tire0(CarSlot *slot, s16 enable)
{
    const CarData *car = &ARRAY_AT(game_car, slot->index);
    const Car *rec = &ARRAY_AT(cars, slot->index);
    s16 lvl = (s16)pp_f2i_s32(rec->magvel);
    s32 flag = lvl >= 21 && (car->flags & 128) != 0;

    pp_car_spark_update(slot, flag, 194, car->TIRER_0_TIRER[0] + k_spark.tire0_x_offset, car->TIRER_0_TIRER[1] + rec->tire0_tradius * 2.0f, car->TIRER_0_TIRER[2], enable);
}
