/*
 * car_tire.h -- the four tire records of a car as a table of member references. The N64 car record holds four 92-byte tire
 * records at +0x430 (tradius, springK, rubdamp, Cstiff, Cfmax, invmi, Zforce, Afmax, k1, k2, k3, l2, l3, m1..m4, patchy, angvel, sliptorque, slipflag); the
 * native Car has them as the members tire0_* .. tire3_* (only the bytes some port touched have members, so they are not one
 * array). A converted function that takes "a tire" takes the car and the tire index and reaches the members through this table.
 */
#ifndef NATIVE_CAR_TIRE_H
#define NATIVE_CAR_TIRE_H
#include "native/nat_idx.h"
#include "native/types.h"

typedef struct CarTireRef {
    f32 *tradius, *spring_k, *rubdamp, *cstiff, *cfmax, *invmi, *zforce, *afmax, *k1, *k2, *k3, *l2, *l3, *m1, *m2, *m3, *m4, *patchy, *angvel, *sliptorque;
    s8 *slipflag;
} CarTireRef;

#define CAR_TIRE_REF(m, n) { &(m)->tire##n##_tradius, &(m)->tire##n##_springK, &(m)->tire##n##_rubdamp, &(m)->tire##n##_PaveCstiff, \
    &(m)->tire##n##_PaveCfmax, &(m)->tire##n##_invmi, &(m)->tire##n##_Zforce, &(m)->tire##n##_Afmax, &(m)->tire##n##_k1, \
    &(m)->tire##n##_k2, &(m)->tire##n##_k3, &(m)->tire##n##_l2, &(m)->tire##n##_l3, &(m)->tire##n##_m1, &(m)->tire##n##_m2, \
    &(m)->tire##n##_m3, &(m)->tire##n##_m4, &(m)->tire##n##_patchy, &(m)->tire##n##_angvel, &(m)->tire##n##_sliptorque, \
    &(m)->tire##n##_slipflag }

/* tire t (0..3) of the car */
static inline CarTireRef car_tire_ref(Car *m, s32 t)
{
    const CarTireRef all[4] = { CAR_TIRE_REF(m, 0), CAR_TIRE_REF(m, 1), CAR_TIRE_REF(m, 2), CAR_TIRE_REF(m, 3) };

    return all[NAT_IDX(t, 4)];
}

/* the harness boundary: the N64 address of a tire record inside a car (0x8014A250 + 2056 * car + 0x430 + 92 * tire) as the car and the
 * tire index (0 when the address is no tire record) */
static inline Car *car_tire_at(u32 tire_addr, s32 *tire)
{
    u32 rel = tire_addr - 0x8014A250u;
    u32 off = rel % 2056u - 0x430u;

    *tire = (s32)(off / 92u);
    return &cars[NAT_IDX(rel / 2056u, 9)];
}
#endif
