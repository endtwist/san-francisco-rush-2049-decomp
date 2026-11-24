/*
 * car_slots_clear — empties the 21 visual slots of a car record.
 *
 * For each of the 21 slots of the car's slot table it sets the callback to 0 and the scene handle to -1.
 *
 * ROM: 0x800B27E4 (52 bytes)
 */
#include "native/types.h"
#include "car_native.h"

void car_slots_clear(s32 car);

/* Empties the 21 scene-node slots of car `car`: no callback, no scene node. */
void car_slots_clear(s32 car)
{
    CarSlot *slots = car_slot_table(car);
    s32 i;

    for (i = 0; i < CAR_SLOT_COUNT; i++) {
        slots[i].cb = 0;
        slots[i].handle = -1;
    }
}
