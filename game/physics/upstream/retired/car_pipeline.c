/*
 * car_pipeline — earlier transcription of the car pipeline phases (retired).
 *
 * Phases A (suspension pass), C (spring state), D (steering assist and
 * anti-spin), E (throttle gating), F (centre-of-mass rescale) and G (force
 * accumulation into velocity), written from the ROM disassembly with the
 * control flow followed one to one. Never checked against captured game
 * frames, and phase G stops after the ground-speed step; it reads the car
 * type from the wrong place (car+0 instead of the player state +0x359). The
 * live ports are the pa_phase_* files.
 *
 * ROM: 0x800CF06C  car_phase_a
 * ROM: 0x800E1C30  car_phase_c
 * ROM: 0x800E1AA0  car_phase_d
 * ROM: 0x800E15A0  car_phase_e
 * ROM: 0x800E1540  car_phase_f
 * ROM: 0x800E114C  car_phase_g
 */

#include "car_physics.h"
#include <math.h>

typedef Vec3 Out3;
extern float g_steerThrottle_f;     /* [0x801243C0] = 12000.0 */
extern float g_0x801243B4, g_0x801243B8;
extern float g_0x80142764;           /* = 37.03 */
extern unsigned gTrackDataA_word0;

/* ---------------------------------------------------------------------------
 * PHASE A — 0x800CF06C (193 instrs): suspension pass
 * Zeroes 12 accumulator floats at +0xC0..+0xEC, runs 0x800C6404 (wheel
 * pre-pass), then a 4-wheel loop calling 0x800C6AA0 (wheel force) and
 * updating the suspension state arrays; ends with 0x800CED3C (tail).
 * ------------------------------------------------------------------------ */
void car_phase_a(Car* car)   /* 0x800CF06C */
{
    /* 1. zero force/torque accumulators (+0xC0 .. +0xEC, 12 floats) */
    for (int i = 0; i < 12; i++)
        ((float*)((char*)car + 0xC0))[i] = 0.0f;

    wheel_pre_pass(car);                 /* 0x800C6404, 423 instrs */
    ((float*)((char*)car + 0x648))[0] = 0.0f;  /* +0x648 */

    /* 2. per-wheel loop (i = 0..3) */
    for (int i = 0; i < 4; i++) {
        Out3 out = {0,0,0};
        float c_old;
        wheel_force(car,                  /* 0x800C6AA0 */
                   &car->contactsWorld1[i],      /* +0x244 + i*0xC */
                   &out,                         /* stack out (sp+0xA8) */
                   &car->suspP[i],                /* +0x60C + i*4 */
                   (char*)car + 0x310 + i*0x24,  /* per-wheel struct */
                   i);
        c_old = car->suspC[i];

        /* suspension compression update (s0 = car + 4*i) */
        float a = car->suspA[i];          /* +0x5DC */
        car->suspV[i] = a - out.y;         /* +0x5CC = A − wheel force Y */
        float v = car->suspV[i];
        if (3.0f < v) {                    /* clamp +3 */
            car->suspC[i] = -v;            /* +0x5EC */
            car->suspV[i] = 3.0f;
            v = 3.0f;
        } else if (v < -3.0f) {
            car->suspV[i] = -3.0f;          /* clamp −3 */
            v = -3.0f;
        }
        if (v < 0.0f) {                    /* compressing → wheel touching */
            car->suspA[i] = v;
            car->wheelFlag[i] = 8;         /* +0x61C (u16) */
            car->suspP[i] = 8.0f;          /* +0x60C */
        }
        float c = car->suspC[i];           /* +0x5EC */
        float delta = c - c_old;           /* vs value read at loop top */
        float f = delta * car->rate638;   /* +0x638 */
        car->suspF[i] = f;                 /* +0x5FC */
        if (f < -40.0f)  car->suspF[i] = -40.0f;
        else if (f > 40.0f) car->suspF[i] =  40.0f;
    }

    phase_a_tail(car);                    /* 0x800CED3C, 204 instrs */
}

/* ---------------------------------------------------------------------------
 * PHASE C — 0x800E1C30 (211 instrs): suspension geometry / spring states
 * Reads springA/B (+0x84/+0x90), wheel flags (+0x618/+0x620), per-wheel
 * structs via type2; updates +0x84/+0x90 and contact vectors.
 * ------------------------------------------------------------------------ */
void car_phase_c(Car* car)   /* 0x800E1C30 */
{
    if (((u8*)car)[0x5A9] == 0) goto tail;      /* +0x5A9 gate */

    float f2 = car->springA;                     /* +0x84 */
    float f4 = car->springC;                     /* +0x90 */
    float f12 = (f4 + f2) * 0.5f;
    if (0.0f < f12) {
        /* wheel-state checks against 8 (touching); spring relaxation via
         * type2[0] (mass); per-wheel contact projection through M. */
        /* (body partially traced) */
    }
tail: ;
}

/* ---------------------------------------------------------------------------
 * PHASE D — 0x800E1AA0 (99 instrs): steering assist / anti-spin
 * Applies throttle-scaled yaw torque to yawState (+0x140) with two speed
 * regimes, then anti-slip corrections from velLocal.x × angVel.y.
 * ------------------------------------------------------------------------ */
void car_phase_d(Car* car)   /* 0x800E1AA0 */
{
    if (car->flags7D4 & 0x10) return;

    float f2;
    if (car->suspP[0] == 8.0f /* +0x60C */ && car->suspP[1] == 8.0f) {
        f2 = 1.0f;                                /* both front wheels down */
    } else {
        f2 = 1.0f;
    }

    /* steering torque: yawState -= throttle(+0x720) × factor × speedTerm */
    float f0 = ((float*)((char*)car + 0x5AC))[0] + ((float*)((char*)car + 0x3D4))[0] * 0.5f;
    if (f0 > 1.0f) f0 = ((float*)((char*)car + 0x3F0))[0];               /* +0x3F0 */
    float spd = ((float*)((char*)car + 0x3F0))[0];

    if (100.0f < spd) {                           /* high-speed regime */
        float t = car->f720 * g_steerThrottle_f;    /* [0x801243C0] */
        car->yawState -= t * f0;
    } else {                                      /* low-speed regime */
        float t = car->f720 * spd * 120.0f;
        car->yawState -= t * f0;
    }

    if (car->velLocal.z >= 0.0f) {                /* moving forward */
        s16 h7CA = *(s16*)((char*)car + 0x7CA);
        if (h7CA != 0) {
            /* anti-spin: if velLocal.x * angVel.y <= 0, correct */
            if (car->velLocal.x * car->angVelLocal.y > 0.0f) return;
            car->yawState -= car->velLocal.x * 100.0f;
        } else {
            if (car->velLocal.x * car->angVelLocal.y <= 0.0f) return;
            if (((float*)((char*)car + 0x3D4))[0] < 0.5f) return;
            float tune = CAR_TYPE2_F(car, 0x24);
            car->yawState -= car->velLocal.x * 100.0f * tune;
        }
    }
}

/* ---------------------------------------------------------------------------
 * PHASE E — 0x800E15A0 (~320 instrs): throttle gating (writes +0x3F8)
 * Computes a 0/1 throttle flag gated on wheel-ground timers, game mode,
 * and the gas byte. (Observed 0 in normal driving — secondary path.)
 * ------------------------------------------------------------------------ */
void car_phase_e(Car* car)   /* 0x800E15A0 */
{
    /* ... prelude (speed/heading processing) ... */

    /* throttle gate (0x800E1930..0x800E19BC):
     * throttle = (suspC[0..3] > gate) && (gTrackDataA != 6) && (in731 != 0) */
    int throttle = 0;
    {
        int ok = 1;
        for (int w = 0; w < 4; w++)
            if (!(0.0f < car->suspC[w])) { ok = 0; break; }
        if (ok && gTrackDataA_word0 != 6 && car->in731 != 0)
            throttle = 1;
    }
    car->throttle3F8 = throttle;                  /* +0x3F8 */

    /* ... post-gate processing ... */
}

/* ---------------------------------------------------------------------------
 * PHASE F — 0x800E1540 (24 instrs): COM rescale
 * ------------------------------------------------------------------------ */
void car_phase_f(Car* car)   /* 0x800E1540 */
{
    float scale = g_0x80142764 / ((float*)((char*)car + 0x5BC))[0];        /* global / field */
    car->acc.x *= scale;                          /* +0x28 */
    car->acc.y *= scale;                          /* +0x2C */
    car->acc.z *= scale;                          /* +0x30 */
    /* then 0x800E1500: out[i] = type1row[i] * v[i] for i=0..2
       (component-wise re-weight of a matrix row by acc) */
    scale_row_by_vec(car, (float*)((char*)car + 0x1C), (Vec3*)((char*)car + 0x28)); /* (car+0x1C, car+0x34) */
}

/* ---------------------------------------------------------------------------
 * PHASE G — 0x800E114C (253+ instrs): force accumulation → velocity
 * Integrates acc (+0x28/+0x2C/+0x30) into velLocal (+0x40/+0x44/+0x48),
 * then angular-velocity and drag processing (tail not fully traced).
 * ------------------------------------------------------------------------ */
void car_phase_g(Car* car)   /* 0x800E114C */
{
    /* velocity integration: velLocal += acc * dt */
    float dx = car->acc.x * car->dt;              /* +0x28 × dt */
    float dy = car->acc.y * car->dt;              /* +0x2C × dt */
    float dz = car->acc.z * car->dt;              /* +0x30 × dt */
    car->velLocal.x += dx;                        /* +0x40 */
    car->velLocal.y += dy;                        /* +0x44 */
    car->velLocal.z += dz;                        /* +0x48 */

    /* velocity deadzone (small velocities zeroed) */
    if (((float*)((char*)car + 0x3D0))[0] < g_0x801243B4) {
        if (fabsf(car->velLocal.x) < g_0x801243B8) car->velLocal.x = 0.0f;
        if (fabsf(car->velLocal.z) < g_0x801243B8) car->velLocal.z = 0.0f;
    }

    /* ground speed: f3F0 = |velLocal| via 0x8008B3C8 (skipped for car
     * type 2 — flying/hover?), capped/scaled by 300.0 (0x4396) */
    /* UNVALIDATED upstream transcription: the ROM reads this byte through
     * gPlayerCarState1[car]+0x359, not from the car struct. Reading +0 here
     * returns the high byte of typeAddr (0x80). Kept as-is pending decomp of
     * phase G (open item). */
    GC_STUB("0x800E114C phase G cartype source unresolved (reads car+0)");
    int cartype = *(u8*)(void*)((char*)car + 0); /* via gPlayerCarState1[car]+0x359 */
    if (cartype != 2) {
        ((float*)((char*)car + 0x3F0))[0] = ground_speed(car);            /* 0x8008B3C8 */
    }
    /* ... continues: 300.0-scaled processing (0x800E1270+) ... */
}
