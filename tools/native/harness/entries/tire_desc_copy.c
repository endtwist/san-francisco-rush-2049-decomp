/*
 * tire_desc_copy -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "dc_car_tire.h"
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"

void tire_desc_copy(const TireDesc *src, Car *m, s32 tire);

static PPRet dc_thunk_tire_desc_copy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 tire;
    Car *m = car_tire_at(a[1].v.i, &tire);

    tire_desc_copy((const TireDesc *)n64_map_host(a[0].v.i), m, tire);
    return r;
}
const PPPortInfo dc_info_tire_desc_copy = { "tire_desc_copy", 0x800D09E8u, "ii", 'v', 32, dc_thunk_tire_desc_copy, 'g' };