/*
 * car_slots_clear -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The argument is the address of a car record; the native function takes the car's index.
 */
#include "../tools/native/harness/n64_thunk.h"
#include "../tools/native/harness/entries/car_address.h"   /* from the game include root: the entry is pasted into a generated unit */

void car_slots_clear(s32 car);

static PPRet dc_thunk_car_slots_clear(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    car_slots_clear(car_index_of(a[0].v.i));
    return r;
}
const PPPortInfo dc_info_car_slots_clear = { "car_slots_clear", 0x800B27E4u, "i", 'v', 32, dc_thunk_car_slots_clear, 'g' };
