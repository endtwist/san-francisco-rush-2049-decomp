/*
 * car_engine — engine speed and drive force on the host car struct.
 *
 * Clamps the engine speed (+0x408) to a minimum, derives the throttle
 * state (+0x420, plus/minus the torque scale) from the throttle demand
 * (+0x3CC) against a torque limit, advances the engine speed by
 * (engine force - throttle state) * type gain * dt, and snaps it to the
 * driveline speed (+0x424 = wheel speed * +0x42C) when the two cross. The
 * output drive force (+0x410) is throttle state * +0x42C and +0x418 is
 * 1 / (1/+0x414 + (+0x42C)^2 / type gain). With no steer selection or
 * zero demand the engine coasts. Statement order follows the ROM so
 * single-precision rounding matches (no fused multiply-add).
 *
 * ROM: 0x800E2AC4 (428 bytes)  car_engine_update
 */
#include "car_physics.h"

/* .rodata constants are read from the RDRAM mirror where the ROM reads them
 * (no ROM-derived value is compiled in). */
#define RO_MIN_RPM       gc_rf32(0x801243D8u)
#define RO_TORQUE_LIMIT  gc_rf32(0x801243DCu)

/* The ROM code 0x800E2AC4..0x800E2C6C:
 *   - f0 = f42C*f42C (+0x42C);
 *   - driveline wheel speed = (+0x41C) * (+0x42C);
 *   - engBig (+0x410) = throttleState * f42C;
 *   - +0x418 = f6 = 1/(1/engA + f42C^2/type[0xA0]).
 * Statement order mirrors the ROM so single-precision rounding matches
 * (build with -ffp-contract=off: MIPS has no fused multiply-add). */
void car_engine_update(Car* car)   /* 0x800E2AC4 */
{
    float f0, f2, f4, f6, f8, f10, f12, f14, f16, f18;
    int v0, t1;

    f14 = RO_MIN_RPM;                         /* lwc1 f14, 0x801243D8 */
    f12 = car->engSpeed;                      /* +0x408 */
    f2  = car->f42C;                          /* +0x42C */
    f0  = f2 * f2;                            /* mul.s f0,f2,f2 */
    if (f12 < f14) {
        car->engSpeed = f14;
        f12 = car->engSpeed;
    }
    f16 = RO_TORQUE_LIMIT;                    /* 0x801243DC */
    f2  = car->engC;                          /* +0x3CC throttle demand */
    if (f16 < f2) {
        f2  = 0.0f;
        f14 = f2;
    } else {
        f4  = f16 - f2;
        f6  = 1.25f;                          /* lui 0x3FA0 */
        f2  = 0.0f;
        f8  = f4 * f6;
        f10 = CAR_TYPE_F(car, 0xA8);
        f14 = f8 * f10;
    }

    if (car->steerA == 0 || f14 == f2) {      /* lh 0x3F4; c.eq.s f14,f2 */
        car->throttleState = f2;              /* +0x420 */
        car->engBig        = f2;              /* +0x410 */
        car->engD          = f12;             /* +0x424 */
        f18 = car->engForce;                  /* +0x404 */
        f4  = CAR_TYPE_F(car, 0xA0);
        f8  = car->dt;                        /* +0x634 */
        f6  = f18 * f4;
        f4  = car->engA;                      /* +0x414 */
        car->engB = f4;                       /* +0x418 = +0x414 */
        f10 = f6 * f8;
        f18 = f12 + f10;
        car->engSpeed = f18;
        return;
    }

    f8  = car->engB2;                         /* +0x41C (pre-phase wheel avg) */
    f10 = car->f42C;                          /* +0x42C */
    f6  = CAR_TYPE2_F(car, 0x10);             /* gear ratio */
    v0  = 0;
    f14 = f14 * f6;
    f2  = f8 * f10;
    if (f2 < f12) v0 = 1;
    car->engD = f2;                           /* +0x424 */
    if (v0 != 0) car->throttleState = f14;    /* +0x420 */
    else         car->throttleState = -f14;

    f2  = car->engForce;                      /* +0x404 */
    f4  = car->throttleState;                 /* +0x420 */
    f18 = car->dt;
    f6  = f2 - f4;
    f8  = CAR_TYPE_F(car, 0xA0);
    f4  = car->engSpeed;                      /* +0x408 */
    f14 = car->engD;                          /* +0x424 */
    f10 = f6 * f8;
    t1  = 0;
    f12 = f10 * f18;
    f16 = f4 + f12;
    if (f14 < f16) t1 = 1;
    if (t1 == v0) {
        car->engSpeed = f16;
    } else {
        car->engSpeed = f14;                  /* +0x408 = +0x424 */
        car->throttleState = f2;              /* +0x420 = +0x404 */
    }

    f2  = 1.0f;
    f6  = car->engA;                          /* +0x414 */
    f10 = CAR_TYPE_F(car, 0xA0);
    f8  = f2 / f6;
    f18 = f0 / f10;
    f10 = car->throttleState;                 /* +0x420 */
    f4  = f8 + f18;
    f8  = car->f42C;                          /* +0x42C */
    f6  = f2 / f4;
    f18 = f10 * f8;
    car->engBig = f18;                        /* +0x410 DRIVE FORCE */
    car->engB   = f6;                         /* +0x418 */
}

/* Notes:
 * - torqueState ±1000: the "throttle applied" indicator (sign = direction).
 * - engC (+0x3CC) is the throttle DEMAND (set from the gas flag +0x72C by
 *   the pre-phase chain — see car_pre_phase.c).
 * - Constants: 1.25 (0x3FA00000), 120.0 (0x42F0), 100.0 (0x42C8).
 */

