/*
 * phys_phase_g — pipeline phase G: velocity update, speed cap and rest damping.
 *
 * Local velocity (car+0x40) += acceleration (car+0x28) * dt (car+0x634). With
 * throttle below a constant the tiny x and z components are zeroed. Speed car+0x3F0
 * is the length of the velocity unless the car's record +0x359 is 2. Over 300 the
 * velocity is scaled back to 300 and the phase ends. Otherwise the angular
 * velocity (car+0x4C) gains angular acceleration * dt, minus damping by the
 * constant at 0x801243BC when car+0x650 (body force length) is nonzero; with all four
 * wheel heights above 0 or car+0x640 set it is also reduced by |w|^2 times a drag
 * constant (0x80114188 or 0x80114184). At speed under 3 the car is stopped when
 * throttle (car+0x3D4) exceeds 0.5 or the up y (car+0x2FC) is negative, and the spin
 * is zeroed when upside down (up y < -0.75) and slow.
 *
 * ROM: 0x800E114C (948 bytes)
 */
#include "physics/physai.h"
#include "rom_calls.h"
#include "state.h"
#include "records.h"

static f32 mag(u32 v) { return vec3_length(v); }

void phys_phase_g(u32 car)
{
    f32 d[3];
    const u32 v = car + 0x40, w = car + 0x4C;
    for (u32 i = 0; i < 3; i++) d[i] = LDF(car + 0x28 + 4 * i) * LDF(car + 0x634);
    for (u32 i = 0; i < 3; i++) STF(v + 4 * i, d[i] + LDF(v + 4 * i));
    if (LDR(Car, car, throttle) < RO_F32(0x801243B4u)) {
        f32 eps = RO_F32(0x801243B8u);
        if (fabsf(LDF(v + 0)) < eps) STF(v + 0, 0.0f);
        if (fabsf(LDF(v + 8)) < eps) STF(v + 8, 0.0f);
    }
    if (LD(game_car, LDH(car + 0x7C6), pl_excluded) != 2)
        STF(car + 0x3F0, mag(v));
    f32 speed = LDF(car + 0x3F0);
    if (speed > 300.0f) {
        f32 k = 300.0f / speed;
        for (u32 i = 0; i < 3; i++) STF(v + 4 * i, LDF(v + 4 * i) * k);
        return;
    }
    for (u32 i = 0; i < 3; i++) d[i] = LDF(car + 0x34 + 4 * i) * LDF(car + 0x634);
    if (LDR(Car, car, vec_length) != 0.0f) {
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
