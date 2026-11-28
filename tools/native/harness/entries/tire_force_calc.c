/*
 * tire_force_calc -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the tire record's address becomes the car and the tire index.
 */
#include "dc_car_tire.h"
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"

void tire_force_calc(Car *m, const f32 *tirev, const f32 *tireuvs, s32 tire_index, f32 torque, f32 *forcevec, f32 suscomp, f32 otsuscomp,
                     f32 springrate, f32 arspringrate, f32 cdamping, f32 rdamping, s32 poortract);

static PPRet dc_thunk_tire_force_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 tire;
    Car *m = (Car *)n64_map_host(a[0].v.i);
    Car *tire_car = car_tire_at(a[3].v.i, &tire);

    (void)tire_car;
    tire_force_calc(m, (const f32 *)n64_map_host(a[1].v.i), (const f32 *)n64_map_host(a[2].v.i), tire, a[4].v.f, (f32 *)n64_map_host(a[5].v.i), a[6].v.f,
                    a[7].v.f, a[8].v.f, a[9].v.f, a[10].v.f, a[11].v.f, (s32)a[12].v.i);
    return r;
}
const PPPortInfo dc_info_tire_force_calc = { "tire_force_calc", 0x800BCBB8u, "iiiififfffffi", 'v', 32, dc_thunk_tire_force_calc, 'g' };
