/* ============================================================================
 * Rush 2049 — AI DRIVER (decompiled from ROM)
 *
 * Found via WRITE watchpoint on AI car gasFlag (car+0x72C):
 *   Core: BPT: 0x800E52B0 wrote 0x0014B184   (slot-1 car, 0x8014AA58 + 0x72C)
 *
 * ARCHITECTURE (validated by live session /tmp/m64dbg_ai4.log):
 *
 *   ai_drive(car)                      0x800E4B58  (~1300 instrs, ends 0x800E5C90)
 *     - car->aiIndex (s16 +0x7C6) selects AI state struct:
 *         ai_state = 0x80152B2C + aiIndex * 0x3B8   (952 bytes each)
 *       (watchpoint regs: slot-1 car 0x8014AA58 -> aiIndex 1 -> s6=0x80152EE4
 *        = 0x80152B2C + 0x3B8 ✓)
 *     - jal 0x800E451C(a0=1, a1=car)     per-car setup/refresh
 *     - path progress: ai_state +0x00/+0x0C floats, +0x24/+0x28 s16 indices;
 *       jal 0x800B9338(idx0, idx1)      index wrap/advance
 *     - waypoint interpolation (0x800E5000..0x800E5058):
 *         reads s16 x/y/z pairs from consecutive path nodes $s1, $s2
 *         (fields +2/+4), lerps by parameter $f0, writes interpolated
 *         xyz to ai_state +0x14/+0x18/+0x1C
 *     - jal 0x800E398C                   steering helper (ai_helper398c_disasm.txt)
 *     - THROTTLE SPEED CONTROLLER (0x800E5074..0x800E52C4) — see below,
 *       writes car->gasFlag (+0x72C)
 *     - steering: jal 0x8008C768 (atan2?) with waypoint x/z; result stored
 *       to car +0x720 (f32) and 0x80153F28[aiIndex]
 *     - mode flag: car +0x7E0 (s16): set when ai_state[0x20] passes
 *       g_raceThreshold (0x801543CC); also from ai_state +0x24 index < 0xB
 *     - tail: jal 0x800E3724 (per-car physics pipeline, the known chain),
 *       jal 0x800E4B58 (next car — walker-style iteration), jal 0x800D4D84,
 *       jal 0x800E05F0, jal 0x800D000C x2
 *
 * CAR ARRAY: base 0x8014A250, stride 0x808 (slot 1 = 0x8014AA58, the AI car
 * caught by the watchpoint; player = slot 0).
 *
 * GLOBALS (ROM values):
 *   0x80153F48[aiIndex] f32  throttle integrator A  (written 1.0 on full gas)
 *   0x80153F68[aiIndex] f32  throttle integrator B  (+= error*k*dt; clamped)
 *   0x80153F28[aiIndex] f32  steer output
 *   0x801543CC           f32  race progress threshold
 *   consts: 0x80124468 (desired-speed scale), 0x8012446C, 0x80124470,
 *           0x80124474 (-1.0?), 0x80124478
 * ==========================================================================*/
#include "car_physics.h"
#include <math.h>

/* ---- AI throttle speed controller (0x800E5074..0x800E52C4), 1:1 ----
 * Validated: the gasFlag write at 0x800E52B0 fired on the live watchpoint.
 *
 * f18  = desired-speed base (from ai_state +0x10, scaled by difficulty
 *        table 0x801161D4[car->type byte 0x801543C8] on one branch)
 * f0   = |car velocity|  (sqrt of vx^2+vy^2+vz^2 from car +0x220/+0x224/+0x228)
 * f2   = f18 * 0x80124468          desired speed
 * err  = f2 - f0
 * if (err > 0) err *= 0.5          (0x3F00)
 * integrator[ai] (0x80153F68) += err * 0x8012446C
 * clamp integrator to [-0.8 (0xBF40), +4.0 (0x4080)] via (v+0.75)/4.0 correction
 * f0 = integrator; if (f0 > 1.0) f0 = 1.0; if (f0 < 0) f0 = 0
 * car->gasFlag (+0x72C) = f0        <-- THE WRITE (0x800E52B0)
 * if (f0 >= 1.0) integratorA[ai] (0x80153F48) = 1.0
 */
/* ---- AI ROUTE SYSTEM (validated from live dump ai_live.bin) ----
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
 * Exported: SFRush2049-decomp/data/ai_routes_track1.json
 *
 * Car assignment: ai_state->routeIdx (+0x28) selects the route;
 * node index (+0x24) advances via wrapped-index helper 0x800B9338
 * (wraps at route end = LAP). Interp param = ai_state[0]/ai_state[0xC]
 * clamped [0,1]; waypoint = lerp(node[i], node[wrapped]) written to
 * ai_state +0x14/+0x18/+0x1C. Target speed = node[6] × 1.4667 (0x80124454)
 * feeds the throttle controller's `desired`.
 */

/* globals — ROM values validated against live race dumps:
 *   g_speedScale    0x80124468 = 1.05       (AI 5% speed boost)
 *   g_throttleIntGain 0x8012446C = 0.183
 *   g_waypointRate  0x80124470 = 108.434    (~AI cruise speed, ft/s)
 *   PI              0x80124474 = 3.14159
 *   TWO_OVER_PI     0x80124478 = 0.63662    (steer angle -> quadrant wrap)
 *   raceThreshold   0x801543CC = 72.933    (mode flag switch point)
 *   difficulty table 0x801161D4 = {0.8, 1.0, 1.25, 1.5}
 * LIVE CHECK: car slot 1 gasFlag = 0.455 == g_throttleIntB[1] = 0.455
 *            car slot 1 steer(+0x720) = 0.005 == g_steerOut[1] = 0.005
 */
/* docs/067: the controller constants and the per-difficulty tables are read
 * from the RDRAM mirror at the ROM's addresses on every use (no ROM-derived
 * value compiled in). The whole AI driver 0x800E4B58 (this block included)
 * is the mirror hand port gamecore/ai/ai_drive.c; this host-struct version
 * stays for the legacy tests (test_physics.c, test/oracle.c). */
#define g_speedScale        gc_rf32(0x80124468u)
#define g_throttleIntGain   gc_rf32(0x8012446Cu)
#define g_aiDifficulty      gc_rs8(0x801543C8u)
#define g_aiDiffScale(d)    gc_rf32(0x801161D4u + 4u * (u32)(d))   /* f32[] per difficulty */
#define g_aiSpeedFloor(d)   gc_rf32(0x801161E4u + 4u * (u32)(d))   /* speed floor per difficulty */
/* Per-AI integrators. 16 slots is a host buffer size (upstream); the game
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

/* AI throttle controller — gamecore rewrite 1:1 from the ROM disassembly
 * 0x800E5074..0x800E52C0 (docs/041). Fixes vs upstream:
 *   - car->gasFlag = clamp01(IntB) (the integrator itself), not IntA — this
 *     is exactly the documented live check "gasFlag 0.455 == IntB[1]";
 *   - the error is halved when OVER speed (want < speed), not under;
 *   - IntB is clamped to [0,1] and written back; IntA clamped separately;
 *   - desired-speed shaping: velWorld.y < 0 -> desired *= diffScale[d],
 *     else desired = max(desired, speedFloor[d]); then *= car+0x7EC;
 *   - difficulty < 2 and (car+0x488 == 0x28 or car+0x4E4 == 0x28) zeroes
 *     both integrators.
 * Validation: physics/test_physics.c "ai" fixtures. */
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
         * -> desired = max(desired, floor[d]). This is a FLOOR, not a cap:
         * an earlier gamecore version had min() here (found by the ROM
         * oracle, physics/test/oracle.c, ai variant 2). */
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
