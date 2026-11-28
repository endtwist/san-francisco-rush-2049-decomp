/*
 * pp_car_spark_update_tire0 -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the first argument is the address of a slot of one of the six car slot tables.
 */
#include "native/layout.h"
#include "render/car_native.h"
#include "../tools/native/harness/entries/car_address.h"   /* from the game include root: the entry is pasted into a generated unit */

void pp_car_spark_update_tire0(CarSlot *slot, s16 enable);

static PPRet dc_thunk_pp_car_spark_update_tire0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_car_spark_update_tire0(car_slot_at(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo dc_info_pp_car_spark_update_tire0 = { "car_spark_update_tire0", 0x8008BB8Cu, "ii", 'v', 32, dc_thunk_pp_car_spark_update_tire0, 'g' };
