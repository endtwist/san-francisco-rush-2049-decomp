/*
 * tire_friction_circle -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the tire record's address becomes the car and the tire index, the two result words
 * are the caller's frame words (worked on as copies and written back).
 */
#include "dc_car_tire.h"
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"

void tire_friction_circle(Car *m, const f32 *tirev, f32 normalforce, f32 torque, s32 tire_index, f32 *sfp, f32 *trp);

static PPRet dc_thunk_tire_friction_circle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 tire;
    Car *m = (Car *)n64_map_host(a[0].v.i);
    Car *tire_car = car_tire_at(a[4].v.i, &tire);
    f32 sf = *(f32 *)n64_ptr(a[5].v.i);
    f32 tr = *(f32 *)n64_ptr(a[6].v.i);

    (void)tire_car;
    tire_friction_circle(m, (const f32 *)n64_map_host(a[1].v.i), a[2].v.f, a[3].v.f, tire, &sf, &tr);
    *(f32 *)n64_ptr(a[5].v.i) = sf;
    *(f32 *)n64_ptr(a[6].v.i) = tr;
    return r;
}
const PPPortInfo dc_info_tire_friction_circle = { "tire_friction_circle", 0x800BC2BCu, "iiffiii", 'v', 32, dc_thunk_tire_friction_circle, 'g' };
