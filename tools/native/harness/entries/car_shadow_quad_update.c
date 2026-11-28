/*
 * car_shadow_quad_update -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the first argument is the address of a slot of one of the six car slot tables.
 */
#include "native/layout.h"
#include "render/car_native.h"
#include "../tools/native/harness/entries/car_address.h"   /* from the game include root: the entry is pasted into a generated unit */

void car_shadow_quad_update(CarSlot *v, s16 op);

static PPRet dc_thunk_car_shadow_quad_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_shadow_quad_update(car_slot_at(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo dc_info_car_shadow_quad_update = { "car_shadow_quad_update", 0x8008D120u, "ii", 'v', 32, dc_thunk_car_shadow_quad_update, 'g' };
