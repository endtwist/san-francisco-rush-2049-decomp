/*
 * car_visuals_update -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The first argument is the address of a slot of a car's slot table; the native function takes the slot record (a CarSlot has no member at its N64
 * offset 0, so the generated entry would pass a token).
 */
#include "../tools/native/harness/nat_thunk.h"
#include "../tools/native/harness/entries/car_address.h"   /* from the game include root: the entry is pasted into a generated unit */

void pp_car_visuals_update(CarSlot *v, s16 op);

static PPRet dc_thunk_pp_car_visuals_update(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    pp_car_visuals_update(car_slot_at(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo dc_info_pp_car_visuals_update = { "car_visuals_update", 0x800924F4u, "ii", 'v', 32, dc_thunk_pp_car_visuals_update, 'g' };
