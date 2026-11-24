/*
 * engine -- computes the engine torque from the torque curve.
 *
 * Called from the pre-phase. Engine angular speed times a constant becomes an rpm, and with the throttle (times 128, or 0 when the car's enabled
 * byte is set) is passed to enginetorque with the car's torque curve; the result goes to the engine torque. The scale constant differs for the
 * enabled byte set, reverse (gear < 0) and forward. Torque is multiplied by 1.5 when both rear road codes are 1 or 2, and by 0.925 when autotrans is
 * set and the gear is not 4. No smoothing of input happens here. The three scale constants are 9.5493 (rad/s to rpm, 60 / 2 pi) and the factor
 * 0.925 is a fourth constant.
 *
 * ROM: 0x800E2F00
 */
#include "native/types.h"

void engine(Car *car);
s16 enginetorque(const Car *m, s16 rpm, s16 throttle, const TorqueCurve *torquecurve);

#define K_RPM_DISABLED 0x1.3193e8p+3f   /* the rpm scale with the enabled byte set */
#define K_RPM_REVERSE  0x1.3193e8p+3f   /* the rpm scale in reverse */
#define K_RPM_FORWARD  0x1.3193e8p+3f   /* the rpm scale going forward */
#define K_TORQUE_AUTO  0x1.d9999ap-1f   /* the torque factor of an automatic car (0.925) */

static f32 torque(Car *car, f32 k, s32 thr)
{
    s16 rpm = (s16)pp_f2i_s32(car->engangvel * k);
    return (f32)enginetorque(car, rpm, (s16)thr, car->torquecurve);
}

void engine(Car *car)
{
    if (car->enabled != 0)
        car->engtorque = torque(car, K_RPM_DISABLED, 0);
    else if (car->gear < 0)
        car->engtorque = torque(car, K_RPM_REVERSE, pp_f2i_s32(car->throttle * 128.0f));
    else
        car->engtorque = torque(car, K_RPM_FORWARD, pp_f2i_s32(car->throttle * 128.0f));
    if ((car->roadcode_2 == 1 || car->roadcode_2 == 2) && (car->roadcode_3 == 1 || car->roadcode_3 == 2))
        car->engtorque = car->engtorque * 1.5f;
    if (car->autotrans != 0 && car->gear != 4)
        car->engtorque = car->engtorque * K_TORQUE_AUTO;
}
