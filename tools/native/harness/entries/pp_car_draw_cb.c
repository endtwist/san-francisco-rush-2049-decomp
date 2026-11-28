/*
 * pp_car_draw_cb -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the first argument is the address of a slot of one of the six car slot tables.
 */
#include "native/layout.h"
#include "render/car_native.h"
#include "../tools/native/harness/entries/car_address.h"   /* from the game include root: the entry is pasted into a generated unit */

void pp_car_draw_cb(CarSlot *ent, s16 alive);

static PPRet dc_thunk_pp_car_draw_cb(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_car_draw_cb(car_slot_at(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo dc_info_pp_car_draw_cb = { "car_draw_cb", 0x80093B20u, "ii", 'v', 32, dc_thunk_pp_car_draw_cb, 'g' };
