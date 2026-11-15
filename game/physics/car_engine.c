/* ============================================================================
 * Rush 2049 — engine/throttle model (decompiled 1:1 from ROM 0x800E2AC4)
 * ROM: 0x800E2AC4 .. 0x800E2C6C (~105 instructions)
 *
 * Validated against clean-race RDRAM dumps (A held vs no button):
 *   +0x404: −25.9 (idle) → +536.5 (throttle)     — engForce
 *   +0x408: 103.6 (idle) → 292.8                 — engSpeed
 *   +0x410: 0 → −11253                            — engBig (force out)
 *   +0x420: 0 → −1000 (fwd) / +1000 (reverse)     — throttleState
 *
 * Tuning globals: [0x801243D8] min RPM, [0x801243DC] torque limit,
 * [0x801243C0] steer-throttle factor. Car-type tables via car->type,
 * car->type2 (gear ratio at type2+0x10, steer tune at type2+0x24,
 * torque tune at type+0xA0, wheel radius-ish at type+0xA8).
 * ==========================================================================*/

#include "car_physics.h"

/* .rodata constants are read from the RDRAM mirror where the ROM reads them
 * (docs/067: no ROM-derived value compiled into gamecore). */
#define RO_MIN_RPM       gc_rf32(0x801243D8u)
#define RO_TORQUE_LIMIT  gc_rf32(0x801243DCu)

/* gamecore rewrite (docs/041): re-transcribed 1:1 from the ROM disassembly
 * of 0x800E2AC4..0x800E2C6C (race dump rdram_race2_true.bin). The upstream
 * C had four offset/formula errors, all fixed here:
 *   - f0 = f42C*f42C (+0x42C), upstream used engD (+0x424);
 *   - drivetrain wheel speed = (+0x41C) * (+0x42C), upstream used +0x418/+0x424;
 *   - engBig (+0x410) = throttleState * f42C, upstream used throttleState * f6;
 *   - +0x418 = f6 = 1/(1/engA + f42C^2/type[0xA0]) (upstream kept that one).
 * Validation: physics/test_physics.c "engine" fixtures (RDRAM post-state
 * replay, bit-exact).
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
 * - The −11253 observed at +0x410 under full throttle is this engBig output.
 * - torqueState ±1000: the "throttle applied" indicator (sign = direction).
 * - engC (+0x3CC) is the throttle DEMAND (set from the gas flag +0x72C by
 *   the pre-phase chain — see car_pre_phase.c).
 * - Constants: 1.25 (0x3FA00000), 120.0 (0x42F0), 100.0 (0x42C8).
 */

/* ==== VALIDATION (clean-race dump raceA.bin, A held, car0) ====
 *
 * ROM constants (read from raceA.bin):
 *   g_minRPM      [0x801243D8] = 104.72      (idle engine speed)
 *   g_torqueLimit [0x801243DC] = 0.80
 *   type  = 0x801108D0 (ROCKET ZX): +0xA0 = 2.5, +0xA4 = 3.3,
 *                                  +0xA8 = 1000.0 (torque scale)
 *   type2 = 0x801116D0: +0x0C = 1.1, +0x10 = 1.0 (gear ratio), +0x24 = 1.0
 *   steer table [0x80110EC0] = {0, 3.1, 1.78, 1.29, 1.0, -3.1, 0, 3.1, 1.78, ...}
 *
 * Observed vs formula (dump values):
 *   f3CC (demand) = 0.0 (full throttle)
 *   f14  = (0.80 - 0.0) * 1.25 * 1000.0 = 1000.0
 *   throttleState (+0x420) = -1000.0            EXACT MATCH
 *   f428 = 3.1 * 1.1 = 3.410                    EXACT MATCH (observed 3.410)
 *   f42C = 3.410 * 3.3 = 11.253                 EXACT MATCH (observed 11.253)
 *   engBig (+0x410) = -1000.0 * 11.253 = -11253.0  EXACT MATCH (observed -11253.0)
 *   idle engSpeed ~103.6  <-> g_minRPM 104.72   MATCH (free-rev decay)
 */
