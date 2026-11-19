/*
 * tire_constants — fills in the derived constants of one tire descriptor.
 *
 * m is the car body and tdes the tire (Cstiff and Cfmax already set); otw is
 * a weight-distribution factor. Zforce (static load) = load * otw / wheelbase
 * * 0.5, then Afmax = 3 * Cfmax * Zforce / Cstiff, the cubic friction-curve
 * coefficients k1, k2, k3, l2, l3, and m1..m4 (m1 = 4.16 / Cfmax). patchy
 * is cleared. The coefficient names follow the arcade tire model.
 *
 * Native: the car is a Car and the tire a tire index 0..3 (car_tire.h: the tire records are the members tire0_* .. tire3_*); the
 * descriptor address of the original is the car plus 0x430 + 92 * tire.
 *
 * ROM: 0x800D08E4 (260 bytes)
 */
#include "pp_rt.h"
#include "native/car_tire.h"
#include "native/types.h"
#include "native/nat.h"

void tire_constants(Car *m, s32 tire, f32 otw);

/* tire_constants @ 0x800D08E4 */
void tire_constants(Car *m, s32 tire, f32 otw)
{
    CarTireRef t = car_tire_ref(m, tire);

    *t.zforce = ((m->mass * otw) / m->wheelbase_5C8) * 0.5f;
    *t.afmax = (((f32)3 * *t.cfmax) * *t.zforce) / *t.cstiff;
    *t.k1 = *t.cstiff / *t.zforce;
    *t.k2 = (*t.k1 * *t.k1) / ((f32)3 * *t.cfmax);
    *t.k3 = ((*t.k1 * *t.k1) * *t.k1) / (((f32)27 * *t.cfmax) * *t.cfmax);
    *t.l2 = *t.k2 + *t.k2;
    *t.l3 = *t.k3 * (f32)3;
    *t.m1 = 4.16f / *t.cfmax;
    *t.m2 = (*t.m1 * *t.m1) * (f32)(1.0 / 3.4);
    *t.m3 = ((*t.m1 * *t.m1) * *t.m1) * (f32)(1.0 / 46.3);
    *t.m4 = (f32)(1.0 / 5.5e-5);
    *t.patchy = (f32)0;
}

PPRet pp_thunk_tire_constants(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 tire;
    Car *m = car_tire_at(a[1].v.i, &tire);

    tire_constants(m, tire, a[2].v.f);
    return r;
}
const PPPortInfo pp_info_tire_constants = { "tire_constants", 0x800D08E4u, "iif", 'v', 32, pp_thunk_tire_constants, 'g' };
