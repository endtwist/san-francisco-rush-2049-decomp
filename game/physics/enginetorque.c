/*
 * enginetorque — engine torque from rpm and throttle.
 *
 * Reads a torque curve of s16 rows (12 entries per throttle step) with
 * bilinear interpolation: the rpm splits into steps of 1150 (clamped to
 * 0..10) and the throttle into steps of 14 (clamped to 0..8). The
 * interpolated value is multiplied by the car type's factor (+8 of the
 * tune table) and a table value from 0x801110C4 indexed by two bytes of
 * the model, and returned as an s16.
 *
 * Native: the model is a Car; its tuning record is Car.params (CarTuning: the torque factor is unk_8), the torque curve is the s16 table
 * torque_curve (TorqueCurve, 12 rpm steps x 10 throttle rows (the row above the last step is read too): 120 words), the car-category
 * factor torque_factors[category].factor[tune_type_B]. The bound of every table index is asserted.
 *
 * ROM: 0x800E2D18 (488 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

static s16 interp(s32 a, s32 b, s32 rem, s32 total);
s16 enginetorque(const Car *m, s16 rpm, s16 throttle, const TorqueCurve *torquecurve);

static s16 interp(s32 a, s32 b, s32 rem, s32 total)
{
    return (s16)(a + pp_div_s32((b - a) * rem, total));
}

/* enginetorque @ 0x800E2D18 */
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
    left = interp(torquecurve->v[NAT_IDX(tindex * 12 + rindex, 120)], torquecurve->v[NAT_IDX(tindex * 12 + rindex + 1, 120)], rrem, 1150 - 1);
    right = interp(torquecurve->v[NAT_IDX((tindex + 1) * 12 + rindex, 120)], torquecurve->v[NAT_IDX((tindex + 1) * 12 + rindex + 1, 120)], rrem, 1150 - 1);
    right = interp(left, right, trem, 14);
    right = (s16)((f32)right * (m->params->torque_gain * torque_factors[NAT_IDX(m->category, 9)].factor[NAT_IDX(m->tune_type, 3)]));
    return right;
}

PPRet pp_thunk_enginetorque(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)(s32)enginetorque((const Car *)nat_map_host(a[0].v.i), (s16)a[1].v.i, (s16)a[2].v.i, (const TorqueCurve *)nat_map_host(a[3].v.i));
    return r;
}
const PPPortInfo pp_info_enginetorque = { "enginetorque", 0x800E2D18u, "iiii", 'i', 16, pp_thunk_enginetorque, 'g' };
