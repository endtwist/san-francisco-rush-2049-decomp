/*
 * tire_slip_factor_get -- returns a slip factor for a car from its traction type.
 *
 * traction type 4 gives 0.75, 3 gives 0.5, 1 gives -0.25, 2 gives -0.5, anything else 0.
 *
 * ROM: 0x800D0AA0 (116 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

f32 tire_slip_factor_get(const Car *car);

f32 tire_slip_factor_get(const Car *car)
{
    if (car->traction_type == 4)
        return 0.75f;
    if (car->traction_type == 3)
        return 0.5f;
    if (car->traction_type == 1)
        return -0.25f;
    if (car->traction_type == 2)
        return -0.5f;
    return 0.0f;
}

PPRet pp_thunk_tire_slip_factor_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.f = tire_slip_factor_get((const Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_tire_slip_factor_get = { "tire_slip_factor_get", 0x800D0AA0u, "i", 'f', 32, pp_thunk_tire_slip_factor_get, 'g' };
