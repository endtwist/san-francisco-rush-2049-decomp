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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

f32 view1_suscomp_offset(const Car *car);

/* view1_suscomp_offset @ 0x800EAFDC */
f32 view1_suscomp_offset(const Car *car)
{
    f32 t = (car->wheelHeight_vj_wheelHeight + car->wheelHeight_1) * 0.5f;
    if (view1_suscomp_rest < t)
        return t - view1_suscomp_rest;
    return 0.0f;
}

PPRet pp_thunk_view1_suscomp_offset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.f = view1_suscomp_offset((const Car *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_view1_suscomp_offset = { "view1_suscomp_offset", 0x800EAFDCu, "i", 'f', 32, pp_thunk_view1_suscomp_offset, 'g' };
