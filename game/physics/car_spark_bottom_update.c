/*
 * car_spark_bottom_update -- updates the underside flicker effect of a car from the speed and a car flag.
 *
 * Slot callback installed by car_part_slots_init, called with the slot and an enable halfword. The effect is flagged on when the car's speed is at
 * least 13 and either the car's topscrape flag is nonzero or bit 0x800 of the car record's flags is set. It then calls car_spark_update with effect
 * id 194, at x 0, y = the tyre 3 position y plus 2 (or plus the tyre 3 radius when the topscrape flag is zero), z = the tyre 3 position z minus 2.
 * The flicker animation is described in car_spark_update.c.
 *
 * ROM: 0x8008B964
 */
#include "physics/car_spark.h"
#include "native/array_bounds.h"

void pp_car_spark_bottom_update(CarSlot *slot, s16 enable);

void pp_car_spark_bottom_update(CarSlot *slot, s16 enable)
{
    s32 car = (s32)(slot->index);
    s16 lvl;
    s32 t;

    lvl = (s16)pp_f2i_s32(ARRAY_AT(cars, car).magvel);
    t = ARRAY_AT(cars, car).topscrape_s8;
    pp_car_spark_update(slot, lvl >= 13 && (t != 0 || (ARRAY_AT(game_car, car).flags & 2048) != 0), 194, 0.0f,
                        ARRAY_AT(game_car, car).TIRER_3_TIRER[1] + (t != 0 ? 2.0f : ARRAY_AT(cars, car).tire3_tradius), ARRAY_AT(game_car, car).TIRER_3_TIRER[2] - 2.0f, enable);
}
