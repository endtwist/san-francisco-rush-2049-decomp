/* gamecore/ai/ai_steer_target.c — 0x800E398C (2396 bytes): AI steering
 * target and target speed, with traffic avoidance (docs/067). IPA in the
 * ROM: car index in s7 (s16). Called by the AI driver 0x800E4B58.
 *
 *   car = 0x8014A250 + n*0x808, rec = 0x80152818 + n*0x3B8, nav = rec+0x314
 *   (+0x10 target speed, +0x14 target vec3, s16 +0x24 point, +0x28 path);
 *   prev[n] = 0x80153F88 + 12n (last target), base[n] = 0x80154138 + 12n.
 *   l = Mᵀ·(nav.target - pos car+0x794) (0x800A61B0, basis car+0x7A0)
 *   exit A: car+0x638 == 0 or speed car+0x3F0 < [0x80124408]:
 *     car+0x7DE = 0, l.x = 0, nav speed = 100, nav target = l, prev = 0
 *   f = u8 point flag (+6) * [0x8012440C]
 *   exit B: speed < f*0.5: l.x *= [0x80124410], nav speed = f*1.5,
 *     nav target = l, prev = 0, car+0x7DE = 0
 *   exit C: l.z < |l.x + l.x|: nav target = l, prev = 0, car+0x7DE = 0
 *   t = raw = l * (speed * dt car+0x634 / |l|) ; k = 1; avoid = 1
 *   other cars i < s8 [0x80152744] (re-read each pass), slot o = s16 +0x7C6 != n:
 *     last = o's car (kept in the ROM's frame slot sp+0x3C: see below)
 *     q = Mᵀ·(o.pos - pos); skip unless !([0x80124418] < q.z² + q.x²)
 *     o mode s8 +0x7CC == 2 && |q.x| < 60 && |q.z| < 200: avoid = 0
 *     skip if q.z < 0 or 8 < |q.x|
 *     x = q.z < 20 ? [0x8012441C] : q.z < 100 ? 1 - (100 - q.z)*[0x80124414] : 1
 *     k = min(k, x)
 *   0x800BEE2C(car, &k)
 *   4|t.x| < |t.z|: t.x -= (1-k)*8 (t.x >= 0) / += (t.x < 0)
 *   else k < [0x80124420]: t.x = (t.x < 0 ? 1 : -1) * (1-k)*4
 *   ty = s8 point flag (+7):
 *     prev.x == 0 && prev.z == 0: t.x = 0, speed *= 1 - (1-k)*[0x80124424]
 *     ty == 5 or s16 last+0x6C4 >= 0: t.x *= [0x80124428]
 *     ty == 2 (or prev zero, unreachable): t = raw, speed *= 1 - (1-k)*[0x8012442C]
 *     ty == 1: t.x = prev.x*[0x80124434] + raw.x*[0x80124430] (prev zero:
 *              t = raw), speed *= 1 - (1-k)*[0x80124438]
 *     ty == 3: t.x = raw.x - base.x; raw = base
 *     ty == 4: t.x = raw.x - base.x
 *     else:    t.x = prev.x*0.5 + t.x*0.5
 *   car+0x7DE = avoid; nav target = t; prev = t; base = raw.
 * ROM quirk kept: the respawn test reads +0x6C4 of the LAST other car the
 * loop looked at (the frame slot holding the car pointer is reused), not of
 * this car; the generated port's source used this car. The car count is a
 * signed byte (lb) and the distance test is !(lim < d2) (NaN passes), as in
 * the ROM; the generated port's source had u8 and <=. */
#include "ai/ai.h"

#define AI_PREV   0x80153F88u
#define AI_BASE   0x80154138u
#define AI_NCARS  0x80152744u
#define PATHS     0x8012E5E8u

static void mat_t(u32 d, u32 out, u32 basis)
{
    pp_call_v(0x800A61B0u, "iii", "mat3t_mul_vec3", 3, pp_ai(d), pp_ai(out), pp_ai(basis));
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
    f32 len = pp_call_f(0x8008B3C8u, "i", "vec3_mag", 1, pp_ai(l));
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
    pp_call_v(0x800BEE2Cu, "ii", "ai_catchup_scale", 2, pp_ai(car), pp_ai(kp));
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
