/* gamecore/physics/pa_phase_g.c — pipeline phase G, 0x800E114C (948 bytes):
 * velocity / angular velocity update, speed cap and rest damping (docs/067).
 *
 *   velLocal car+0x40 += acc car+0x28 * dt car+0x634
 *   throttle car+0x3D0 < [.rodata 0x801243B4]: |v.x|, |v.z| < [0x801243B8] -> 0
 *   speed car+0x3F0 = |velLocal| (0x8008B3C8) unless the car's record
 *     (0x80152818 + slot car+0x7C6 * 0x3B8) +0x359 == 2
 *   speed > 300: velLocal *= 300 / speed; done.
 *   d = angular acc car+0x34 * dt; if car+0x650 (|body force|) != 0:
 *     d -= angVel car+0x4C * [0x801243BC]
 *   angVel += d
 *   all four wheel heights car+0x5EC..0x5F8 > 0 (airborne) or car+0x640:
 *     k = |angVel|^2 * (car+0x640 ? [0x80114188] : [0x80114184]); angVel -= angVel*k
 *   speed < 3 && (car+0x3D4 > 0.5 || up.y car+0x2FC < 0): v.x = v.z = 0
 *   speed < 3 && up.y < -0.75 && |angVel| < 0.5: angVel = 0
 * The upstream transcription (car_pipeline.c, removed) read the record byte
 * from car+0 and stopped after the speed. .rodata values from the mirror. */
#include "physics/physai.h"

static f32 mag(u32 v) { return pp_call_f(0x8008B3C8u, "i", "vec3_mag", 1, pp_ai(v)); }

void phys_phase_g(u32 car)
{
    f32 d[3];
    const u32 v = car + 0x40, w = car + 0x4C;
    for (u32 i = 0; i < 3; i++) d[i] = LDF(car + 0x28 + 4 * i) * LDF(car + 0x634);
    for (u32 i = 0; i < 3; i++) STF(v + 4 * i, d[i] + LDF(v + 4 * i));
    if (LDF(car + 0x3D0) < RO_F32(0x801243B4u)) {
        f32 eps = RO_F32(0x801243B8u);
        if (fabsf(LDF(v + 0)) < eps) STF(v + 0, 0.0f);
        if (fabsf(LDF(v + 8)) < eps) STF(v + 8, 0.0f);
    }
    if (LDB(PA_RECS + (u32)LDH(car + 0x7C6) * PA_REC_STRIDE + 0x359) != 2)
        STF(car + 0x3F0, mag(v));
    f32 speed = LDF(car + 0x3F0);
    if (speed > 300.0f) {
        f32 k = 300.0f / speed;
        for (u32 i = 0; i < 3; i++) STF(v + 4 * i, LDF(v + 4 * i) * k);
        return;
    }
    for (u32 i = 0; i < 3; i++) d[i] = LDF(car + 0x34 + 4 * i) * LDF(car + 0x634);
    if (LDF(car + 0x650) != 0.0f) {
        f32 k = RO_F32(0x801243BCu);
        for (u32 i = 0; i < 3; i++) d[i] = d[i] - LDF(w + 4 * i) * k;
    }
    for (u32 i = 0; i < 3; i++) STF(w + 4 * i, d[i] + LDF(w + 4 * i));
    if ((LDF(car + 0x5EC) > 0.0f && LDF(car + 0x5F0) > 0.0f && LDF(car + 0x5F4) > 0.0f && LDF(car + 0x5F8) > 0.0f) ||
        LDB(car + 0x640)) {
        f32 m = mag(w);
        f32 k = m * m * (LDB(car + 0x640) ? RO_F32(0x80114188u) : RO_F32(0x80114184u));
        for (u32 i = 0; i < 3; i++) { f32 x = LDF(w + 4 * i); STF(w + 4 * i, x - x * k); }
    }
    if (LDF(car + 0x3F0) < 3.0f && (LDF(car + 0x3D4) > 0.5f || LDF(car + 0x2FC) < 0.0f)) {
        STF(v + 0, 0.0f);
        STF(v + 8, 0.0f);
    }
    if (LDF(car + 0x3F0) < 3.0f && LDF(car + 0x2FC) < -0.75f && mag(w) < 0.5f) {
        STF(w + 0, 0.0f);
        STF(w + 4, 0.0f);
        STF(w + 8, 0.0f);
    }
}
