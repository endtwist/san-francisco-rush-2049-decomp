/*
 * view1_suscomp_offset — returns the suspension compression offset of a car.
 *
 * Returns max(0, (the two wheel compressions averaged) - view1_suscomp_rest), the compressions being the car's wheelHeight_vj_wheelHeight and
 * wheelHeight_1.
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
