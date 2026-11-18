/*
 * antispin_gain_get — returns a car's anti-spin gain.
 *
 * Starts from the gain table entry of the car's traction type and tune type (traction rows of three floats), then adds or
 * subtracts a constant by the car type's body class (class 0 adds, class 2 subtracts).
 *
 * Native: the car is a Car; the table is antispin_gain[traction_type].gain[tune_type_B] (AntispinRow x 5, spec), the body class
 * is car_type_body_class[car_type].class, the two constants are k_antispin.gain_plus / gain_minus.
 *
 * ROM: 0x800D0A34 (140 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

f32 antispin_gain_get(const Car *car);

/* antispin_gain_get @ 0x800D0A34 */
f32 antispin_gain_get(const Car *car)
{
    f32 gain = antispin_gain[NAT_IDX(car->traction_type, 5)].gain[NAT_IDX(car->tune_type_B, 3)];
    s8 body_class = car_type_body_class[NAT_IDX(car->car_type, 16)].class;
    if (body_class == 0)
        gain = gain + k_antispin.gain_plus;
    else if (body_class == 2)
        gain = gain - k_antispin.gain_minus;
    return gain;
}

PPRet pp_thunk_antispin_gain_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.f = antispin_gain_get((const Car *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_antispin_gain_get = { "antispin_gain_get", 0x800D0A34u, "i", 'f', 32, pp_thunk_antispin_gain_get, 'g' };
