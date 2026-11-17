/*
 * ai_driver — AI throttle controller on the host car struct.
 *
 * The part of the AI driver that sets the gas pedal: the target speed
 * (nav state +0x10) is scaled by the per-difficulty factor when the car
 * is falling (vy < 0), otherwise floored by the per-difficulty minimum,
 * then multiplied by car+0x7EC. At difficulty below 2 with the byte at
 * car+0x488 or +0x4E4 equal to 40, both integrators are zeroed. Otherwise
 * the speed error (halved when over speed) is integrated into the gas
 * value; below -0.75 the excess feeds the brake integrator. Both are
 * clamped to [0,1] and the gas goes to the car's gas field (+0x72C).
 * The game itself runs the mirror port in ai/ai_drive.c; this version
 * serves the host-struct tests. The comments below the header describe
 * the route table (0x8012E5E8) and the controller constants.
 *
 * ROM: part of 0x800E4B58 (ai_drive), 0x800E5074..0x800E52C4
 */
#include "car_physics.h"
#include <math.h>

/* ---- AI throttle speed controller (0x800E5074..0x800E52C4) ----
 * See ai_throttle_control below; the gas value is written at 0x800E52B0. */
/* ---- AI route system ----
 * Route table @ 0x8012E5E8: 4 entries × 8 bytes {+0: node count, +4: node array ptr}
 * Node format (8 bytes): s16 E, s16 U, s16 S (FEET, world frame),
 *                         u8 targetSpeed, u8 flag
 *   route 0: 644 nodes, 12,697 ft, speed 181 flat, flags {2:601, 3:21, 5:22}
 *   route 1: 650 nodes, 12,822 ft, speed 113..180 (REAL corner-braking
 *            profile, peak ~152-153), flags {2:614, 3:27, 5:9}
 *   route 2: 650 nodes, 12,811 ft, speed 180 flat, flags {2:624, 3:26}
 *   route 3: 651 nodes, 12,837 ft, speed 180 flat, flags {2:609, 3:42}
 * All start/end at the start line (E~1855-1885, S~1850-1880, U~531)
 * = full laps with racing-line spread. flag 2 = normal node,
 * flag 3 = special (~26-42), flag 5 = rare (9-22) — jump/overtake markers.
 *
 * Car assignment: ai_state->routeIdx (+0x28) selects the route;
 * node index (+0x24) advances via wrapped-index helper 0x800B9338
 * (wraps at route end = LAP). Interp param = ai_state[0]/ai_state[0xC]
 * clamped [0,1]; waypoint = lerp(node[i], node[wrapped]) written to
 * ai_state +0x14/+0x18/+0x1C. Target speed = node[6] × 1.4667 (0x80124454)
 * feeds the throttle controller's `desired`.
 */

/* globals (ROM values):
 *   g_speedScale    0x80124468 = 1.05       (AI 5% speed boost)
 *   g_throttleIntGain 0x8012446C = 0.183
 *   g_waypointRate  0x80124470 = 108.434    (~AI cruise speed, ft/s)
 *   PI              0x80124474 = 3.14159
 *   TWO_OVER_PI     0x80124478 = 0.63662    (steer angle -> quadrant wrap)
 *   raceThreshold   0x801543CC = 72.933    (mode flag switch point)
 *   difficulty table 0x801161D4 = {0.8, 1.0, 1.25, 1.5}
 */
/* The controller constants and the per-difficulty tables are read from the
 * RDRAM mirror at the ROM's addresses on every use. The whole AI driver
 * 0x800E4B58 (this block included) is ported in game/ai/ai_drive.c; this
 * host-struct version stays for the host-struct tests. */
#define g_speedScale        gc_rf32(0x80124468u)
#define g_throttleIntGain   gc_rf32(0x8012446Cu)
#define g_aiDifficulty      gc_rs8(0x801543C8u)
#define g_aiDiffScale(d)    gc_rf32(0x801161D4u + 4u * (u32)(d))   /* f32[] per difficulty */
#define g_aiSpeedFloor(d)   gc_rf32(0x801161E4u + 4u * (u32)(d))   /* speed floor per difficulty */
/* Per-AI integrators. 16 slots is a host buffer size; the game
 * indexes them by car+0x7C6. */
float g_throttleIntA[16];  /* 0x80153F48 */
float g_throttleIntB[16];  /* 0x80153F68 */
float g_steerOut[16];      /* 0x80153F28 */

void ai_load_globals_from_rdram(void)
{
    gc_read_f32s(0x80153F48, g_throttleIntA, 16);
    gc_read_f32s(0x80153F68, g_throttleIntB, 16);
    gc_read_f32s(0x80153F28, g_steerOut, 16);
}

/* AI throttle controller, from the ROM code 0x800E5074..0x800E52C0:
 *   - car->gasFlag = clamp01(IntB) (the integrator itself), not IntA (the integrator
 *     itself), not IntA;
 *   - the error is halved when OVER speed (want < speed), not under;
 *   - IntB is clamped to [0,1] and written back; IntA clamped separately;
 *   - desired-speed shaping: velWorld.y < 0 -> desired *= diffScale[d],
 *     else desired = max(desired, speedFloor[d]); then *= car+0x7EC;
 *   - difficulty < 2 and (car+0x488 == 0x28 or car+0x4E4 == 0x28) zeroes
 *     both integrators. */
void ai_throttle_control(Car* car, const float* aiState)
{
    float f0, f2, f16, f18, vy, err;
    int ai = CAR_AI_INDEX(car);
    int d = g_aiDifficulty;

    f16 = 0.0f;
    vy  = car->velWorld.y;                               /* +0x224 */
    f18 = aiState[0x10 / 4];
    if (vy < 0.0f) {
        f18 = f18 * g_aiDiffScale(d);
    } else {
        /* 0x800E50D0..0x800E50E4: c.lt.s f18,f0 ; bc1fl skip ; mov.s f18,f0
         * -> desired = max(desired, floor[d]). This is a FLOOR, not a cap. */
        f0 = g_aiSpeedFloor(d);
        if (f18 < f0) f18 = f0;
    }
    f18 = f18 * CAR_F7EC(car);

    if (d < 2 && (*(s8*)((char*)car + 0x488) == 0x28 ||
                  *(s8*)((char*)car + 0x4E4) == 0x28)) {
        g_throttleIntB[ai] = f16;
        f0 = g_throttleIntB[ai];
        g_throttleIntA[ai] = f16;
    } else {
        float vx = car->velWorld.x, vz = car->velWorld.z;
        f0 = sqrtf((vx * vx + vy * vy) + vz * vz);
        f2 = f18 * g_speedScale;                          /* want */
        err = f2 - f0;
        if (f2 < f0) err = err * 0.5f;
        g_throttleIntB[ai] = g_throttleIntB[ai] + err * g_throttleIntGain;
        f0 = g_throttleIntB[ai];
        if (f0 < -0.75f) {
            g_throttleIntA[ai] = g_throttleIntA[ai] - (f0 + 0.75f) / 4.0f;
        } else {
            g_throttleIntA[ai] = f16;
        }
    }
    if (f0 < f16) {
        g_throttleIntB[ai] = f16;
        f0 = g_throttleIntB[ai];
    } else if (1.0f < f0) {
        g_throttleIntB[ai] = 1.0f;
        f0 = g_throttleIntB[ai];
    }
    f2 = g_throttleIntA[ai];
    if (f2 < f16)        g_throttleIntA[ai] = f16;
    else if (1.0f < f2)  g_throttleIntA[ai] = 1.0f;
    car->gasFlag = f0;                                    /* 0x800E52B0/52C0 */
    /* tail (0x800E52C4+): waypoint advance by dt*0x80124470, atan2 steering —
     * not decompiled here. */
}
