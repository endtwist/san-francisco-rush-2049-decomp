/*
 * tire_desc_copy — copies the first six floats of a tire descriptor.
 *
 * Copies 24 bytes from the descriptor at arg0 to the one at arg1.
 *
 * Native: the source is a TireDesc (six floats, the table at 0x8011F814), the destination the first six members of a car's tire
 * record (car_tire.h: tradius, springK, rubdamp, Cstiff, Cfmax, invmi).
 *
 * ROM: 0x800D09E8 (52 bytes)
 */
#include "native/car_tire.h"

void tire_desc_copy(const TireDesc *src, Car *m, s32 tire);

/* tire_desc_copy @ 0x800D09E8 */
void tire_desc_copy(const TireDesc *src, Car *m, s32 tire)
{
    CarTireRef t = car_tire_ref(m, tire);

    *t.tradius = src->v[0];
    *t.spring_k = src->v[1];
    *t.rubdamp = src->v[2];
    *t.cstiff = src->v[3];
    *t.cfmax = src->v[4];
    *t.invmi = src->v[5];
}
