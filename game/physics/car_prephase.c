/*
 * car_prephase — per-car pre-phase on the host car struct: engine throttle
 * and the distribution of drive force to the axles.
 *
 * car_steer_torque: the steer-selected ratio from the table at 0x80110EC0
 * (rows of 6 floats by drive type) times the tune value gives +0x428 and
 * times the type's +0xA4 gives +0x42C. car_pre_phase: runs the optional
 * auto-shift sub (when the byte at +0xA is set), input smoothing and the
 * steer torque, sets +0x41C to the mean rear wheel spin, runs the engine,
 * then adds the drive force +0x410 to the rear/front axle values (+0x3BC /
 * +0x3C0): half and half when the gate byte +0x5A8 is clear or the wheel
 * loads sum below 500, otherwise all to one axle or in proportion to the
 * loads. Finally +0x4FC and +0x558 are set to twice +0x418.
 *
 * ROM: 0x800E32CC (356 bytes)  car_pre_phase
 * ROM: 0x800E2C70 (80 bytes)  car_steer_torque
 */
#include "car_physics.h"

/* 0x800E2C70 — steer → drive geometry (torque table lookup)
 * Table at 0x80110EC0, byte offset driveType*24 + steer*4 (ROM: sll/subu/sll
 * = ×24), i.e. rows of 6 floats {0, 3.1, 1.78, 1.29, 1.0, -3.1}. */
void car_steer_torque(Car* car)   /* 0x800E2C70 */
{
    int driveType = car->driveType;             /* lb 9(a0): SIGNED byte */
    int steer     = car->steerA;                /* +0x3F4 (s16, input) */
    /* gear-ratio table 0x80110EC0 (rows of 6 floats), read from the mirror */
    float t = gc_rf32(0x80110EC0u + 4u * (u32)(driveType * 6 + steer));
    float tune = CAR_TYPE2_F(car, 0xC);         /* = 1.1 */
    /* ROM stores +0x428 then re-loads it for the +0x42C product
     * (0x800E2CA8..0x800E2CB4); same rounding as below. */
    car->f428 = t * tune;
    car->f42C = car->f428 * CAR_TYPE_F(car, 0xA4);        /* × 3.3 */
}

/* 0x800E2F00 — input smoothing (reads steerA +0x3F4; ~105 instrs) */
void car_input_smooth(Car* car);   /* 0x800E2F00 */

/* 0x800E31D4 — optional sub (gated on car->byte_A) */
void car_pre_sub(Car* car);        /* 0x800E31D4 */

/* 0x800E32CC — the pre-phase (ROM code 0x800E32CC..0x800E3424). The wheel
 * average goes to +0x41C (engB2); the tail sets +0x4FC and +0x558. */
void car_pre_phase(Car* car)   /* 0x800E32CC */
{
    float f0, f2, f12, f14;

    if ((s8)car->preSubFlag != 0)                /* lb 0xA(a0) */
        car_pre_sub(car);                        /* 0x800E31D4 */

    car_input_smooth(car);                       /* 0x800E2F00 */
    car_steer_torque(car);                       /* 0x800E2C70 */

    car->engB2 = (car->f58C + car->f530) * 0.5f; /* +0x41C = avg wheel spin */

    car_engine_update(car);                      /* 0x800E2AC4 (car_engine.c) */

    /* distribute engine force to the axle accumulators */
    f12 = *(float*)((char*)car + 0x8C);
    f14 = *(float*)((char*)car + 0x80);
    f2  = f12 + f14;
    if ((s8)car->gate5A8 == 0 || f2 < 500.0f) {  /* 0x43FA0000 */
        f0 = car->engBig * 0.5f;
        car->axleRear  = car->axleRear  + f0;    /* +0x3BC */
        car->axleFront = car->axleFront + f0;    /* +0x3C0 */
    } else if (f14 <= 0.0f) {
        car->axleRear  = 0.0f;
        car->axleFront = car->axleFront + car->engBig;
    } else if (f12 <= 0.0f) {
        car->axleFront = 0.0f;
        car->axleRear  = car->axleRear + car->engBig;
    } else {
        f0 = car->engBig;
        car->axleRear  = car->axleRear  + (f0 * f14) / f2;
        car->axleFront = car->axleFront + (f0 * f12) / f2;
    }
    f0 = car->engB * 2.0f;                       /* +0x418 × 2 */
    *(float*)((char*)car + 0x4FC) = f0;
    *(float*)((char*)car + 0x558) = f0;
}

/* Phase B 0x800E23A4: game/physics/pa_phase_b.c (mirror port). */
