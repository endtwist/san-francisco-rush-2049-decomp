/*
 * fe_car_slots_reset — resets the car-select slot table and the 16 car-sound records of the front end (overlay image A).
 *
 * The model byte of each of the 13 slots (slots[]) becomes the slot's own index, and each of the 16 records of the table at 0x803BA230
 * (12 bytes: a word, a state byte and a flag byte) becomes word 0xFFFFFFFF, state 0, flag 0xFF.
 *
 * ROM: 0x8039156C (116 bytes)  fe_car_slots_reset
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void fe_car_slots_reset(void);

void fe_car_slots_reset(void)
{
    s32 i;

    for (i = 0; i < 13; i++)
        NAT_AT(slots, i).model = (u8)i;
    for (i = 0; i < 16; i++) {
        car_sound_records[i].handle = 0xFFFFFFFFu;
        car_sound_records[i].car = (s8)0xFF;
        car_sound_records[i].in_use = 0;
    }
}
