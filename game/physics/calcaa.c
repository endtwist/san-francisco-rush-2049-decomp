/*
 * calcaa — angular acceleration from a moment.
 *
 * out[i] = moment[i] * inverse inertia[i], the diagonal inverse inertia
 * being the floats 3..5 of the record that the first argument points at.
 * Arguments: (model, moment, out).
 *
 * Native: the model is a Car, its record is the parameter record Car.tires (CarSpec, floats at +0xC, +0x10, +0x14), the moment and
 * the result are three consecutive floats of a car (M_x.., AA_x..: checked consecutive below).
 *
 * ROM: 0x800E1500 (64 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

_Static_assert(offsetof(Car, M_y_20) == offsetof(Car, M_x) + 4 && offsetof(Car, M_z) == offsetof(Car, M_x) + 8, "M is not three consecutive floats");
_Static_assert(offsetof(Car, AA_y_38) == offsetof(Car, AA_x) + 4 && offsetof(Car, AA_z) == offsetof(Car, AA_x) + 8, "AA is not three consecutive floats");

void calcaa(const Car *model, const f32 *moment, f32 *out);

/* calcaa @ 0x800E1500 */
void calcaa(const Car *model, const f32 *moment, f32 *out)
{
    const CarSpec *spec = model->tires;

    out[0] = moment[0] * spec->unk_C;
    out[1] = moment[1] * spec->unk_10;
    out[2] = moment[2] * spec->unk_14;
}

PPRet pp_thunk_calcaa(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    calcaa((const Car *)nat_map_host(a[0].v.i), (const f32 *)nat_map_host(a[1].v.i), (f32 *)nat_map_host(a[2].v.i));
    return r;
}
const PPPortInfo pp_info_calcaa = { "calcaa", 0x800E1500u, "iii", 'v', 32, pp_thunk_calcaa, 'g' };
