/*
 * view1_suscomp_offset — returns the suspension compression offset of a car.
 *
 * Returns max(0, (compression[0] + compression[1]) / 2 - rest) from car +0x75C
 * and +0x760.
 *
 * Native: the car is a Car; the two compression words are wheelHeight_vj_wheelHeight and unk_760 (spec `field`), the rest
 * length is the global word view1_suscomp_rest.
 *
 * ROM: 0x800EAFDC (76 bytes)
 */
#include "native/types.h"

f32 view1_suscomp_offset(const Car *car)
{
    f32 t = (car->wheelHeight_vj_wheelHeight + car->wheelHeight_1) * 0.5f;
    if (view1_suscomp_rest < t)
        return t - view1_suscomp_rest;
    return 0.0f;
}
