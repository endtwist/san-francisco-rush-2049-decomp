/*
 * tire_constants -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The original takes the car and the address of a tire descriptor inside it; the native function takes the car and the tire index: the index is
 * derived from the address (car_tire_at).
 */
#include "native/car_tire.h"
#include "native/types.h"
#include "native/nat.h"

void tire_constants(Car *m, s32 tire, f32 otw);

static PPRet dc_thunk_tire_constants(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 tire;
    Car *m = car_tire_at(a[1].v.i, &tire);

    tire_constants(m, tire, a[2].v.f);
    return r;
}
const PPPortInfo dc_info_tire_constants = { "tire_constants", 0x800D08E4u, "iif", 'v', 32, dc_thunk_tire_constants, 'g' };
