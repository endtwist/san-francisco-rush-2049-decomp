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
            result = value * tire_alpha_inv_dampspeed_pos;
    } else if (z < 0.0f) {
        if (z > -4.0e2f)
            result = -value / z;
        else
            result = value * tire_alpha_inv_dampspeed_neg;
    }
    return result;
}

PPRet pp_thunk_tire_slip_alpha_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 v[3];
    v[0] = nb_get_f32(a[0].v.i);
    v[1] = 0.0f;                          /* not read */
    v[2] = nb_get_f32(a[0].v.i + 8);
    r.f = pp_tire_slip_alpha_calc(v);
    return r;
}
const PPPortInfo pp_info_tire_slip_alpha_calc = { "tire_slip_alpha_calc", 0x800BC21Cu, "i", 'f', 32, pp_thunk_tire_slip_alpha_calc, 'g' };
