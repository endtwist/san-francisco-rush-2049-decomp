/*
 * ai_steer_target — turns the AI's path target into a steering target and
 * target speed, with traffic avoidance.
 *
 * The target point is moved into the car's frame. Three early exits
 * (car+0x638 clear or speed below a constant; speed below half the point's
 * speed flag; target behind the car) replace the target with the local
 * vector and reset the previous target. Otherwise the target is scaled to
 * speed * dt and every other car within a distance limit and ahead of this
 * one reduces a factor k (full speed far away, a smaller one close in),
 * which slows the target speed and nudges the target sideways (x). The
 * point's type byte (+7) then picks how the new target blends with the
 * previous one and the stored base. car+0x7DE records whether the car may
 * keep avoiding (cleared when a mode-2 car is alongside).
 * ROM quirks kept: the respawn test reads +0x6C4 of the last other car the
 * loop looked at, not of this car; the car count is a signed byte and the
 * distance test is !(limit < d2), so NaN passes.
 *
 * ROM: 0x800E398C (2396 bytes)
 */
#include "ai/ai.h"

#define AI_PREV   0x80153F88u
#define AI_BASE   0x80154138u
#define AI_NCARS  0x80152744u
#define PATHS     0x8012E5E8u

static void mat_t(u32 d, u32 out, u32 basis)
{
    pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(d), pp_ai(out), pp_ai(basis));
}

void ai_steer_target(u32 a_n)
{
    PP_FRAME(fp, 32);
    const u32 d = fp + 0, l = fp + 12;
    s16 n = (s16)a_n;
    u32 car = PA_CARS + (u32)(s32)n * PA_CAR_STRIDE;
    u32 rec = PA_RECS + (u32)(s32)n * PA_REC_STRIDE;
    u32 nav = rec + 0x314;
    u32 prev = AI_PREV + (u32)(s32)n * 12u;
    u32 last = car;
    for (u32 k = 0; k < 3; k++) STF(d + 4 * k, LDF(nav + 0x14 + 4 * k) - LDF(car + 0x794 + 4 * k));
    mat_t(d, l, car + 0x7A0);
    if (LDF(car + 0x638) == 0.0f || LDF(car + 0x3F0) < RO_F32(0x80124408u)) {
        STB(car + 0x7DE, 0);
        STF(l + 0, 0.0f);
        STF(nav + 0x10, 100.0f);
        for (u32 k = 0; k < 3; k++) STF(nav + 0x14 + 4 * k, LDF(l + 4 * k));
        for (u32 k = 0; k < 3; k++) STF(prev + 4 * k, 0.0f);
        return;
    }
    u32 pt = LDUW(PATHS + 8 * (u32)(s32)LDH(nav + 0x28) + 4) + (u32)(s32)LDH(nav + 0x24) * 8u;
    f32 f = (f32)LDUB(pt + 6) * RO_F32(0x8012440Cu);
    if (LDF(car + 0x3F0) < f * 0.5f) {
        STF(l + 0, LDF(l + 0) * RO_F32(0x80124410u));
        u32 pt2 = LDUW(PATHS + 8 * (u32)(s32)LDH(nav + 0x28) + 4) + (u32)(s32)LDH(nav + 0x24) * 8u;
        STF(nav + 0x10, (f32)LDUB(pt2 + 6) * RO_F32(0x8012440Cu) * 1.5f);
        for (u32 k = 0; k < 3; k++) STF(nav + 0x14 + 4 * k, LDF(l + 4 * k));
        for (u32 k = 0; k < 3; k++) STF(prev + 4 * k, 0.0f);
        STB(car + 0x7DE, 0);
        return;
    }
    if (LDF(l + 8) < fabsf(LDF(l + 0) + LDF(l + 0))) {
        for (u32 k = 0; k < 3; k++) STF(nav + 0x14 + 4 * k, LDF(l + 4 * k));
        for (u32 k = 0; k < 3; k++) STF(prev + 4 * k, 0.0f);
        STB(car + 0x7DE, 0);
        return;
    }
    f32 len = pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(l));
    f32 g = LDF(car + 0x3F0) * LDF(car + 0x634) / len;
    f32 t[3], raw[3], mypos[3];
    for (u32 k = 0; k < 3; k++) { t[k] = LDF(l + 4 * k) * g; raw[k] = t[k]; }
    for (u32 k = 0; k < 3; k++) mypos[k] = LDF(car + 0x794 + 4 * k);
    u32 kp = fp + 24;                      /* k lives in memory: 0x800BEE2C gets &k */
    STF(kp, 1.0f);
    s16 avoid = 1;
    for (s16 i = 0; i < LDB(AI_NCARS); i++) {
        s16 o = LDH(PA_CARS + (u32)(s32)i * PA_CAR_STRIDE + 0x7C6);
        if (o == n)
            continue;
        u32 oc = PA_CARS + (u32)(s32)o * PA_CAR_STRIDE;
        last = oc;
        for (u32 k = 0; k < 3; k++) STF(d + 4 * k, LDF(oc + 0x794 + 4 * k) - mypos[k]);
        mat_t(d, l, car + 0x7A0);
        f32 qx = LDF(l + 0), qz = LDF(l + 8);
        if (RO_F32(0x80124418u) < qz * qz + qx * qx)
            continue;
        if (LDB(oc + 0x7CC) == 2 && fabsf(LDF(l + 0)) < 60.0f && fabsf(LDF(l + 8)) < 200.0f)
            avoid = 0;
        qz = LDF(l + 8); qx = LDF(l + 0);
        if (qz < 0.0f)
            continue;
        if (8.0f < fabsf(qx))
            continue;
        f32 x;
        if (qz < 20.0f)
            x = RO_F32(0x8012441Cu);
        else if (qz < 100.0f)
            x = 1.0f - (100.0f - qz) * RO_F32(0x80124414u);
        else
            x = 1.0f;
        if (x < LDF(kp))
            STF(kp, x);
    }
    pp_call_v(0x800BEE2Cu, "ii", "ai_moving_body_slow_factor", 2, pp_ai(car), pp_ai(kp));
    f32 k = LDF(kp);
    if (fabsf(t[0]) * 4.0f < fabsf(t[2])) {
        if (t[0] < 0.0f)
            t[0] = t[0] + (1.0f - k) * 8.0f;
        else
            t[0] = t[0] - (1.0f - k) * 8.0f;
    } else if (k < RO_F32(0x80124420u)) {
        if (t[0] < 0.0f)
            t[0] = (1.0f - k) * 4.0f;
        else
            t[0] = -(1.0f - k) * 4.0f;
    }
    u32 base = AI_BASE + (u32)(s32)n * 12u;
    u32 pt3 = LDUW(PATHS + 8 * (u32)(s32)LDH(nav + 0x28) + 4) + (u32)(s32)LDH(nav + 0x24) * 8u;
    s8 ty = LDB(pt3 + 7);
    f32 p0 = LDF(prev + 0);
    if (p0 == 0.0f && LDF(prev + 8) == 0.0f) {
        t[0] = 0.0f;
        STF(nav + 0x10, LDF(nav + 0x10) * (1.0f - (1.0f - k) * RO_F32(0x80124424u)));
    } else if (ty == 5 || LDH(last + 0x6C4) >= 0) {
        t[0] = t[0] * RO_F32(0x80124428u);
    } else if (ty == 2 || (p0 == 0.0f && LDF(prev + 8) == 0.0f)) {
        for (u32 c = 0; c < 3; c++) t[c] = raw[c];
        STF(nav + 0x10, LDF(nav + 0x10) * (1.0f - (1.0f - k) * RO_F32(0x8012442Cu)));
    } else if (ty == 1) {
        if (p0 == 0.0f && LDF(prev + 8) == 0.0f)
            for (u32 c = 0; c < 3; c++) t[c] = raw[c];
        else
            t[0] = p0 * RO_F32(0x80124434u) + raw[0] * RO_F32(0x80124430u);
        STF(nav + 0x10, LDF(nav + 0x10) * (1.0f - (1.0f - k) * RO_F32(0x80124438u)));
    } else if (ty == 3) {
        t[0] = raw[0] - LDF(base + 0);
        for (u32 c = 0; c < 3; c++) raw[c] = LDF(base + 4 * c);
    } else if (ty == 4) {
        t[0] = raw[0] - LDF(base + 0);
    } else {
        t[0] = p0 * 0.5f + t[0] * 0.5f;
    }
    STB(car + 0x7DE, (s8)avoid);
    for (u32 c = 0; c < 3; c++) STF(nav + 0x14 + 4 * c, t[c]);
    for (u32 c = 0; c < 3; c++) STF(prev + 4 * c, t[c]);
    for (u32 c = 0; c < 3; c++) STF(base + 4 * c, raw[c]);
}
