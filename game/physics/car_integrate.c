/* ============================================================================
 * Rush 2049 car physics — INTEGRATOR (decompiled 1:1 from ROM)
 *
 * ROM: 0x800D0424 .. 0x800D0800 (478 instructions)
 * Disassembly source: /tmp/integrator_disasm.txt
 *
 * Car struct (base = 0x8014A250 in race state; "gTrackDataB"):
 *   +0x028  Vec3  localVecA        (COM offset? local-frame vector A)
 *   +0x040  Vec3  velLocal         BODY-FRAME velocity
 *   +0x04C  Vec3  angVelLocal      BODY-FRAME angular velocity (Euler rates)
 *   +0x0F4  Vec3  contactsLocal[4] local-frame contact vectors (set 1)
 *   +0x214  Vec3  worldVecA        = M * localVecA
 *   +0x220  Vec3  velWorld         = M * velLocal
 *   +0x22C  Vec3  pos              world position (E, U, S)
 *   +0x238  Vec3  prevPos          copy of pos at frame start
 *   +0x244  Vec3  contactsWorld1[4]
 *   +0x274  Vec3  contactsWorld2[4]
 *   +0x2E0  Vec3  euler             (integrated from angVel when mode==4)
 *   +0x2EC  Mtx3  M                orientation matrix (3x3, col-major,
 *                                     0x2EC/0x2F8/0x304 = the 3 columns)
 *   +0x5DC  f32   timers[4]  (= suspA[0..3]; clamp loop reads only 4)
 *   +0x634  f32   dt
 *   +0x710  u32   flags             (low 10 bits: 0x3FF = active/airborne?)
 *   +0x720  Quat  q                 orientation quaternion (init path only)
 *
 * Helpers:
 *   0x8009E820  mat3_mul_vec3(out, v, M)     out[r] = sum_c v[c]*M[c][r]
 *   0x8008B424  vec3_inv_len(v)               1/sqrt(|v|^2) w/ epsilon at 0x80123888
 *   0x800D03DC  car_rotate_euler(dAngles, M) applies per-axis rotations:
 *                 0x80090E9C (Y), 0x80090F44 (X), 0x8009EA68 (Z);
 *                 sin @ 0x80008730, cos @ 0x800088F0
 *   0x800A61B0  (velWorld, velLocal, M) — velocity re-map
 *   0x800CF290  car_flag_reset(car)
 *
 * Globals:
 *   0x8014A110  gTrackDataA->word0 — compared to 4 (game mode?)
 *   0x801427A1  byte flag (reinit control)
 * ==========================================================================*/

#include <math.h>
#include "car_physics.h"  /* shared ROM-offset Car struct */

extern void mat3_mul_vec3(Vec3* out, const Vec3* v, const float* M); /* 0x8009E820 */
extern float vec3_inv_len(const Vec3* v);                              /* 0x8008B424 */
extern void car_rotate_euler(const Vec3* d, float* M);                /* 0x800D03DC */
extern void car_vel_remap(const Vec3* vw, Vec3* vl, const float* M);  /* 0x800A61B0 */
extern void car_flag_reset(Car* c);                                   /* 0x800CF290 */

#define gTrackDataA_word0 gc_r32(0x8014A110u)    /* game mode word, read from the mirror */
#define gReinitFlag       gc_rs8(0x801427A1u)    /* lb 0x801427A1 */

/* gamecore rewrite (docs/041), 1:1 against the ROM disassembly of
 * 0x800D0424..0x800D07FC. Fixes vs upstream:
 *   - 0x800A61B0 is velLocal = M^T * velWorld (transpose), not M * velLocal;
 *   - timer correction adds M * (0, maxExcess, 0), not M * posDelta (the ROM
 *     reuses the stack temp: x,z zeroed, y = running max);
 *   - contact set 1 source rows are type+0x70+i*0xC (car->typeAddr table),
 *     not car+0x34;
 *   - the stack temp holds posDelta, then angDelta, then the timer max, as in
 *     the ROM.
 * Validation: physics/test/oracle.c (C == ROM) and test_physics.c replays. */
void car_integrate(Car* car)   /* 0x800D0424 */
{
    Vec3 t;                                           /* sp+0xA4 */
    Vec3 corr;                                        /* sp+0x98 */
    float maxExcess;
    const char* type;

    car->prevPos = car->pos;                          /* 0x800D0448 */
    mat3_mul_vec3(&car->worldVecA, &car->localVecA, car->M);
    mat3_mul_vec3(&car->velWorld,  &car->velLocal,  car->M);

    t.x = car->velWorld.x * car->dt;
    t.y = car->velWorld.y * car->dt;
    t.z = car->velWorld.z * car->dt;
    car->pos.x = car->pos.x + t.x;                    /* 0x800D04E4 */
    car->pos.y = car->pos.y + t.y;                    /* 0x800D04F8 */
    car->pos.z = car->pos.z + t.z;                    /* 0x800D0508 */

    t.x = car->angVelLocal.x * car->dt;
    t.y = car->angVelLocal.y * car->dt;
    t.z = car->angVelLocal.z * car->dt;
    if (gTrackDataA_word0 == 4) {
        car->euler.x = car->euler.x + t.x;
        car->euler.y = car->euler.y + t.y;
        car->euler.z = car->euler.z + t.z;
    }
    car_rotate_euler(&t, car->M);                     /* 0x800D0568 */

    if ((car->flags710 & 0x3FF) == 0x3FF) {
        if (gReinitFlag != 0) {
            car_flag_reset(car);                      /* 0x800D0594 */
        } else {
            for (int c = 0; c < 3; c++) {
                float il = vec3_inv_len((Vec3*)(car->M + 3 * c));
                car->M[3 * c + 0] = car->M[3 * c + 0] * il;
                car->M[3 * c + 1] = car->M[3 * c + 1] * il;
                car->M[3 * c + 2] = car->M[3 * c + 2] * il;
            }
        }
    }
    car_vel_remap(&car->velWorld, &car->velLocal, car->M);   /* 0x800D0640 */

    /* 4 "timers" (+0x5DC..+0x5E8 = suspA[0..3]): running-max clamp (ROM
     * quirk: only a timer that raises the running max is clamped to 0.5).
     * The ROM loop 0x800D0660..0x800D068C runs v0 = 0,4,8,12 (slti v0,0x10
     * after v0 += 4): FOUR passes, one lwc1 0x5DC(s1) each, s1 += 4. An
     * earlier gamecore version looped 16 times (wrong; refuted in docs/051,
     * now checked against the ROM by physics/test/oracle.c). */
    maxExcess = 0.0f;
    for (int i = 0; i < 4; i++) {
        float e = car->timers[i] - 0.5f;
        if (maxExcess < e) {
            maxExcess = e;
            car->timers[i] = 0.5f;
        }
    }
    if (0.0f < maxExcess) {
        t.x = 0.0f; t.y = maxExcess; t.z = 0.0f;
        mat3_mul_vec3(&corr, &t, car->M);             /* 0x800D06B4 */
        car->pos.x = car->pos.x + corr.x;
        car->pos.y = car->pos.y + corr.y;
        car->pos.z = car->pos.z + corr.z;
    }

    type = CAR_TYPE(car);                             /* lw t0, 0(s4) */
    for (int i = 0; i < 4; i++) {
        const float* src = (const float*)(type + 0x70 + i * 0xC);
        t.x = src[0];
        t.y = car->timers[i] + src[1];
        t.z = src[2];
        mat3_mul_vec3(&car->contactsWorld1[i], &t, car->M);
        car->contactsWorld1[i].x = car->pos.x + car->contactsWorld1[i].x;
        car->contactsWorld1[i].y = car->pos.y + car->contactsWorld1[i].y;
        car->contactsWorld1[i].z = car->pos.z + car->contactsWorld1[i].z;
    }
    for (int i = 0; i < 4; i++) {
        mat3_mul_vec3(&car->contactsWorld2[i], &car->contactsLocal2[i], car->M);
        car->contactsWorld2[i].x = car->pos.x + car->contactsWorld2[i].x;
        car->contactsWorld2[i].y = car->pos.y + car->contactsWorld2[i].y;
        car->contactsWorld2[i].z = car->pos.z + car->contactsWorld2[i].z;
    }
}

/* Validation (RDRAM dumps win_*.bin, car @ 0x8014A250, base 0x8013C000):
 *
 *   velLocal at win_600 = (-x, ~0, +130) ft/s  → local +z = FORWARD,
 *   matching the car model's local frame (nose = +z) exactly.
 *
 *   M (col-major, +0x2EC) is a perfect rotation matrix (all column
 *   norms = 1.000) in every dump.
 *
 *   Consecutive-dump test (30 frames = 0.5 s apart):
 *     actual_move(600→630) = (-142.9,   8.6, -140.0)
 *     M×velLocal           = (-128.5,  16.6, -150.4)  ← same direction
 *     ratio actual/(velWorld×0.5s) ≈ 2.0-2.2× in every pair
 *
 *   ⇒ pos += velWorld × dt holds with dt = 1/30 (field +0x634), and the
 *   physics effectively advances 2× wall-clock time (dt=1/30 at 60 fps,
 *   or double-stepping per frame). The famous "Rush speed feel": 130 ft/s
 *   body velocity ≈ 260 ft/s world traversal per wall second.
 *
 *   Store PCs match watchpoint hits: 0x800D04E4 (pos.x), 0x800D04F8
 *   (pos.y), 0x800D0508 (pos.z) — seen firing at 60 Hz in sessions 4/6.
 *
 * gamecore validation (docs/041 sec. 4.1): the whole function, with its
 *   callees, is byte-identical to the ROM code run in the physics oracle
 *   (test/oracle.c) across clamp/correction, euler, renormalize, flag-reset,
 *   dead-zone and large-angle variants. (The "dt = 1/30" note above is from
 *   upstream: dt is per car and variable, docs/041 sec. 3.3.)
 */
