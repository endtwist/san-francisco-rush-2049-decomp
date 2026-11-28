/*
 * enginetorque -- engine torque from rpm and throttle.
 *
 * Reads the torque curve (torque_curve, s16 rows of 12 entries per throttle step) with bilinear interpolation: the rpm splits into steps of 1150
 * (clamped to 0..10) and the throttle into steps of 14 (clamped to 0..8). The interpolated value is multiplied by the car type's torque factor (the
 * first float of the tuning record Car.params, a CarTuning) and the car-category factor torque_factors[category].factor[tune_type_B], and returned
 * as an s16. An index past a table reads what the original's address names there (ARRAY_AT).
 *
 * ROM: 0x800E2D18
 */
#include "native/types.h"
#include "native/array_bounds.h"

static s16 interp(s32 a, s32 b, s32 rem, s32 total);
s16 enginetorque(const Car *m, s16 rpm, s16 throttle, const TorqueCurve *torquecurve);

static s16 interp(s32 a, s32 b, s32 rem, s32 total)
{
    return (s16)(a + pp_div_s32((b - a) * rem, total));
}

s16 enginetorque(const Car *m, s16 rpm, s16 throttle, const TorqueCurve *torquecurve)
{
    s16 rindex = (s16)pp_div_s32(rpm, 1150);
    s16 rrem = (s16)pp_rem_s32(rpm, 1150);
    s16 tindex;
    s16 trem;
    s16 left;
    s16 right;

    if (rindex < 0) {
        rindex = 0;
        rrem = 0;
    }
    if (rindex >= 11) {
        rindex = 10;
        rrem = 1150 - 1;
    }
    tindex = (s16)pp_div_s32(throttle, 14);
    trem = (s16)pp_rem_s32(throttle, 14);
    if (tindex >= 9) {
        tindex = 8;
        trem = 13;
    }
    left = interp(ARRAY_AT(torquecurve->v, tindex * 12 + rindex), ARRAY_AT(torquecurve->v, tindex * 12 + rindex + 1), rrem, 1150 - 1);
    right = interp(ARRAY_AT(torquecurve->v, (tindex + 1) * 12 + rindex), ARRAY_AT(torquecurve->v, (tindex + 1) * 12 + rindex + 1), rrem, 1150 - 1);
    right = interp(left, right, trem, 14);
    right = (s16)((f32)right * (m->params->torque_gain * ARRAY_AT(ARRAY_AT(torque_factors, m->category).factor, m->tune_type)));
    return right;
}
