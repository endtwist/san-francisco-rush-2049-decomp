/*
 * tire_desc_copy -- copies the first six floats of a tire descriptor.
 *
 * Copies a TireDesc (six floats, an entry of the descriptor table) into the first six members of a car's tire record (car_tire.h: tradius, springK,
 * rubdamp, Cstiff, Cfmax, invmi).
 *
 * ROM: 0x800D09E8
 */
#include "native/car_tire.h"

void tire_desc_copy(const TireDesc *src, Car *m, s32 tire);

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
