/*
 * car_slots_clear — empties the 21 visual slots of a car record.
 *
 * Starting at arg0+272, for each of 21 slots of 24 bytes it sets the callback
 * word (+20) to 0 and the scene handle (+6) to -1.
 *
 * ROM: 0x800B27E4 (52 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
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

PPRet pp_thunk_car_slots_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_slots_clear(car_index_of(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_slots_clear = { "car_slots_clear", 0x800B27E4u, "i", 'v', 32, pp_thunk_car_slots_clear, 'g' };
