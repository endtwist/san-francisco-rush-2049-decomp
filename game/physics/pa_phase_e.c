/* gamecore/physics/pa_phase_e.c — pipeline phase E, 0x800E15A0 (1280 bytes):
 * torque sum (docs/067). The upstream "throttle gating" transcription
 * (car_pipeline.c, removed) was wrong: this phase accumulates the torque.
 *
 *   torque car+0x1C = 0
 *   wheels i = 0..3, arm r = params(car+0)+0x70 + 12i:
 *     tire force  f = car+0x64 + 12i, arm.y += suspension car+0x5CC[i];
 *     body force  f = car+0xC4 + 12i, arm.y = 0;
 *     torque += f x arm  (x: f.y*r.z - f.z*r.y, y: f.z*r.x - f.x*r.z,
 *                         z: f.x*r.y - f.y*r.x)
 *   if !(car+0x7D4 & 0x10) && all wheel heights car+0x5EC[i] > 5 && game
 *   mode [0x8014A110] != 6:
 *     gear-lock s16 car+0x3F8 = (car+0x731 != 0);
 *     if set and the record's (0x80152818 + slot*0x3B8) +0x380 model m != 0:
 *       g = car+0x5B8, k = speed car+0x3F0:
 *       torque.x -= m+0x14 * g * k
 *       torque.z += m+0x10 * g * k * (s8 [0x80140A04] ? -1 : 1)
 *   else car+0x3F8 = 0
 *   torque += car+0x13C. */
#include "physics/physai.h"

static void add_cross(u32 car, u32 f, const f32 r[3])
{
    f32 c0 = LDF(f + 4) * r[2] - LDF(f + 8) * r[1];
    f32 c1 = LDF(f + 8) * r[0] - LDF(f + 0) * r[2];
    f32 c2 = LDF(f + 0) * r[1] - LDF(f + 4) * r[0];
    STF(car + 0x1C, LDF(car + 0x1C) + c0);
    STF(car + 0x20, LDF(car + 0x20) + c1);
    STF(car + 0x24, LDF(car + 0x24) + c2);
}

void phys_phase_e(u32 car)
{
    f32 r[3];
    STF(car + 0x1C, 0.0f);
    STF(car + 0x20, 0.0f);
    STF(car + 0x24, 0.0f);
    u32 arm = LDUW(car + 0) + 0x70;
    for (u32 i = 0; i < 4; i++) {
        for (u32 k = 0; k < 3; k++) r[k] = LDF(arm + 12 * i + 4 * k);
        r[1] = r[1] + LDF(car + 0x5CC + 4 * i);
        add_cross(car, car + 0x64 + 12 * i, r);
    }
    for (u32 i = 0; i < 4; i++) {
        for (u32 k = 0; k < 3; k++) r[k] = LDF(arm + 12 * i + 4 * k);
        r[1] = 0.0f;
        add_cross(car, car + 0xC4 + 12 * i, r);
    }
    if (!(LDW(car + 0x7D4) & 0x10) && LDF(car + 0x5EC) > 5.0f && LDF(car + 0x5F0) > 5.0f && LDF(car + 0x5F4) > 5.0f &&
        LDF(car + 0x5F8) > 5.0f && LDW(0x8014A110u) != 6) {
        STH(car + 0x3F8, LDB(car + 0x731) ? 1 : 0);
        if (LDH(car + 0x3F8)) {
            u32 rec = PA_RECS + (u32)LDH(car + 0x7C6) * PA_REC_STRIDE;
            u32 m = LDUW(rec + 0x380);
            if (m) {
                f32 g = LDF(car + 0x5B8), k = LDF(car + 0x3F0);
                STF(car + 0x1C, LDF(car + 0x1C) - LDF(m + 0x14) * g * k);
                s32 sign = LDB(0x80140A04u) ? -1 : 1;
                STF(car + 0x24, LDF(car + 0x24) + LDF(LDUW(rec + 0x380) + 0x10) * g * k * (f32)sign);
            }
        }
    } else {
        STH(car + 0x3F8, 0);
    }
    for (u32 k = 0; k < 3; k++) STF(car + 0x1C + 4 * k, LDF(car + 0x1C + 4 * k) + LDF(car + 0x13C + 4 * k));
}
