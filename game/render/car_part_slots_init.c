/*
 * car_part_slots_init — sets up the five part slots of a car.
 *
 * Does nothing when game-state bit 3 is set. Otherwise fills slots 1 to 5 of the car's slot table: the spark callback of each (the four tires
 * and the underside), state -1, the car, and the scene-node id of the part, taken from the car's player record (car_part_slots[idx].details_1C_[4..8],
 * one per slot).
 *
 * ROM: 0x800AC8D4 (232 bytes)
 */
#include "native/types.h"
#include "car_native.h"

void car_part_slots_init(s16 idx);

/* Sets up the five part slots (slots 1 to 5 of the car's table) unless bit 3 of the game state is set: the callback of each, state -1, the car,
 * and the scene-node id of the part from the car's player record. */
void car_part_slots_init(s16 idx)
{
    static const CarSlotFn callbacks[5] = { pp_car_spark_update_tire1, pp_car_spark_update_tire3, pp_car_spark_update_tire0, pp_car_spark_update_tire2, pp_car_spark_bottom_update };
    CarSlot *slots;
    const CarPartSlot *rec;
    s32 k;

    if (gstate & 8)
        return;
    slots = car_slot_table(idx);
    rec = &NAT_AT(car_part_slots, idx);
    for (k = 0; k < 5; k++) {
        slots[1 + k].cb = callbacks[k];
        slots[1 + k].state = -1;
        slots[1 + k].index = idx;
        slots[1 + k].handle = (s16)rec->details_1C_[4 + k];
    }
}
