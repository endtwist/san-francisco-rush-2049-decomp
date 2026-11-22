/*
 * engine (engine) — computes the engine torque from the torque curve.
 *
 * Called from the pre-phase. Engine angular speed times a constant becomes an rpm, and with the throttle (times 128, or 0
 * when the car's enabled byte is set) is passed to enginetorque with the car's torque curve; the result goes to the engine
 * torque. The scale constant differs for the enabled byte set, reverse (gear < 0) and forward. Torque is multiplied by
 * 1.5 when both rear road codes are 1 or 2, and by 0.925 when autotrans is set and the gear is not 4. No smoothing of input
 * happens here. The three scale constants are 9.5493 (rad/s to rpm, 60 / 2 pi), rodata words 0x801243E0, E4 and E8 of the ROM,
 * and 0x801243EC is 0.925.
 *
 * dc-const: 801243E0=4118C9F4,801243E4=4118C9F4,801243E8=4118C9F4,801243EC=3F6CCCCD   (the rodata words compiled in)
 *
 * ROM: 0x800E2F00 (428 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef engine   /* rom_calls.h: the registry call macro of this function */
#undef enginetorque

void engine(Car *car);
s16 enginetorque(const Car *m, s16 rpm, s16 throttle, const TorqueCurve *torquecurve);

#define K_RPM_DISABLED 0x1.3193e8p+3f   /* 0x801243E0 */
#define K_RPM_REVERSE  0x1.3193e8p+3f   /* 0x801243E4 */
#define K_RPM_FORWARD  0x1.3193e8p+3f   /* 0x801243E8 */
#define K_TORQUE_AUTO  0x1.d9999ap-1f   /* 0x801243EC */

static f32 torque(Car *car, f32 k, s32 thr)
{
    s16 rpm = (s16)pp_f2i_s32(car->engangvel * k);
    return (f32)enginetorque(car, rpm, (s16)thr, car->torquecurve);
}

void engine(Car *car)
{
    if (car->enabled != 0)
        car->engtorque = torque(car, K_RPM_DISABLED, 0);
    else if (car->gear_3F4 < 0)
        car->engtorque = torque(car, K_RPM_REVERSE, pp_f2i_s32(car->throttle * 128.0f));
    else
        car->engtorque = torque(car, K_RPM_FORWARD, pp_f2i_s32(car->throttle * 128.0f));
    if ((car->roadcode_2_614 == 1 || car->roadcode_2_614 == 2) && (car->roadcode_3_618 == 1 || car->roadcode_3_618 == 2))
        car->engtorque = car->engtorque * 1.5f;
    if (car->autotrans != 0 && car->gear_3F4 != 4)
        car->engtorque = car->engtorque * K_TORQUE_AUTO;
}

PPRet pp_thunk_engine(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    engine((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_engine = { "engine", 0x800E2F00u, "i", 'v', 32, pp_thunk_engine, 'h' };
