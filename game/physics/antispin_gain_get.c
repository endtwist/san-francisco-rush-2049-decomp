/*
 * antispin_gain_get -- returns a car's anti-spin gain.
 *
 * Starts from the gain table entry of the car's traction type and tune type (antispin_gain[traction_type].gain[tune_type_B], rows of three floats),
 * then adds or subtracts a constant by the car type's body class (car_type_body_class[car_type].class: class 0 adds k_antispin.gain_plus, class 2
 * subtracts k_antispin.gain_minus).
 *
 * ROM: 0x800D0A34
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat_bounds.h"

f32 antispin_gain_get(const Car *car);

f32 antispin_gain_get(const Car *car)
{
    f32 gain = NAT_AT(antispin_gain[NAT_IDX(car->traction_type, 5)].gain, car->tune_type);
    s8 body_class = NAT_AT(car_type_body_class, car->car_type).class;
    if (body_class == 0)
        gain = gain + k_antispin.gain_plus;
    else if (body_class == 2)
        gain = gain - k_antispin.gain_minus;
    return gain;
}
