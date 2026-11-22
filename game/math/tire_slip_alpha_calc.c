/*
 * tire_slip_alpha_calc — divides a vector's x by its z, guarding small |z|.
 *
 * Returns x / z for 0 < z < 400 and -x / z for -400 < z < 0 (the sign is flipped for
 * negative z, so the result is x / |z|). Beyond +/-400 it returns x times a constant
 * (0x80123E04 for positive z, 0x80123E08 for negative z), and for z = 0 it returns x.
 *
 * ROM: 0x800BC21C (160 bytes)
 * Native: float pointer to contiguous storage; the thunk copies the words into a buffer (nat_nb.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

f32 pp_tire_slip_alpha_calc(const f32 *vector);

/* x / |z| of the vector (x = vector[0], z = vector[2]) for 0 < |z| < 400, x times a constant beyond, x for z = 0. */
f32 pp_tire_slip_alpha_calc(const f32 *vector)
{
    f32 value = vector[0];
    f32 result = value;
    f32 z = vector[2];
    if (z > 0.0f) {
        if (z < 4.0e2f)
            result = value / z;
        else
            result = value * unk_80123E04;
    } else if (z < 0.0f) {
        if (z > -4.0e2f)
            result = -value / z;
        else
            result = value * unk_80123E08;
    }
    return result;
}
