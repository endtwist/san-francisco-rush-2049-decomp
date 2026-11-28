/*
 * fe_car_slots_reset — resets the car-select slot table and the 16 car-sound records of the front end.
 *
 * The model byte of each of the 13 slots (slots[]) becomes the slot's own index, and each of the 16 car_sound_records becomes handle 0xFFFFFFFF, car 0xFF, not in use.
 *
 * ROM: 0x8039156C (116 bytes)  fe_car_slots_reset
 */
#include "native/types.h"
#include "native/array_bounds.h"

void fe_car_slots_reset(void)
{
    s32 i;

    for (i = 0; i < 13; i++)
        ARRAY_AT(slots, i).model = (u8)i;
    for (i = 0; i < 16; i++) {
        ARRAY_AT(car_sound_records, i).handle = 0xFFFFFFFFu;
        ARRAY_AT(car_sound_records, i).car = (s8)0xFF;
        ARRAY_AT(car_sound_records, i).in_use = 0;
    }
}
