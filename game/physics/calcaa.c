/*
 * calcaa -- angular acceleration from a moment.
 *
 * out[i] = moment[i] * inverse inertia[i], the diagonal inverse inertia being the three floats after the mass entries of the car's parameter record
 * (Car.tires, a CarSpec). Arguments: (model, moment, out); the moment and the result are three consecutive floats of a car (M_x.., AA_x..).
 *
 * ROM: 0x800E1500
 */
#include "native/types.h"

_Static_assert(offsetof(Car, M_y) == offsetof(Car, M_x) + 4 && offsetof(Car, M_z) == offsetof(Car, M_x) + 8, "M is not three consecutive floats");
_Static_assert(offsetof(Car, AA_y) == offsetof(Car, AA_x) + 4 && offsetof(Car, AA_z) == offsetof(Car, AA_x) + 8, "AA is not three consecutive floats");

void calcaa(const Car *model, const f32 *moment, f32 *out);

void calcaa(const Car *model, const f32 *moment, f32 *out)
{
    const CarSpec *spec = model->tires;

    out[0] = moment[0] * spec->INVI_x;
    out[1] = moment[1] * spec->INVI_y;
    out[2] = moment[2] * spec->INVI_z;
}
