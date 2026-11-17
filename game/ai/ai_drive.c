/* game/ai/ai_drive.c — the AI driver 0x800E4B58 (2268 bytes), whole
 * function: path following, look-ahead target, target speed, the throttle
 * law (0x800E5074..0x800E52C4, previously the only decompiled block:
 * game/physics/ai_driver.c ai_throttle_control) and steering (docs/067).
 * Called by the car update 0x800E56F8 for AI cars.
 *
 *   nav = record(slot car+0x7C6) + 0x314 (see ai_path_search.c)
 *   0x800E451C(1, car, nav)                                  (path search)
 *   d <= along (nav+0xC <= nav+0): point = next (0x800B9338), nav+0x20 =
 *     clock, 0x800E451C(0, ...); else along < 0: point = prev (0x800DC080),
 *     0x800E451C(0, ...)
 *   t = clamp(along / d, 0, 1); speed nav+0x10 = lerp of the two point flags
 *     (u8 +6) * [0x80124454]; |across| a: a < [0x80124458] -> x1, 80 < a ->
 *     x[0x8012445C], else x(1 - a²[0x80124460]); floor 28.
 *   look-ahead: rem = along + 80 - d, seg = d; while 0 < rem: step one point
 *     (0x800B9338 on path nav+0x28, re-read each step), seg = |q - p|
 *     (float of the s16 deltas), rem -= seg.
 *   seg < [0x80124464]: 0x800B74A0(5); 0x800B71D4(0x50, 0xA0, 0x80120E50)
 *     (debug message: zero-length segment), w = 1; else w = (seg + rem)/seg
 *   target nav+0x14 = p + (q - p) * clamp(w, 0, 1)
 *   0x800E398C(slot) (IPA s7)                                (steer target)
 *   throttle law: s = nav speed; vy car+0x224 < 0: s *= [0x801161D4 + 4*dif]
 *     else s = max(s, [0x801161E4 + 4*dif]) (speed floor per difficulty,
 *     dif = s8 [0x801543C8]); s *= car+0x7EC.
 *     dif < 2 && (s8 car+0x488 == 40 || s8 car+0x4E4 == 40): gas G
 *     (0x80153F68 + 4 slot) = 0, brake B (0x80153F48 + 4 slot) = 0;
 *     else e = s*[0x80124468] - |v car+0x220|; G += (e or e/2 when
 *     negative) * [0x8012446C]; G < -0.75: B -= (G + 0.75)/4 else B = 0.
 *     G, B clamped to [0, 1]; car+0x72C = G, car+0x728 = B.
 *   steering: target.x *= dt car+0x634 * [0x80124470];
 *     a = 0x8008C768(target.z, target.x) (atan2), clamped to [0, [0x80124474]];
 *     st = 1 - a*[0x80124478] -> 0x80153F28 + 4 slot and car+0x720.
 *   car+0x7E0 = (clock - nav+0x20 > 1) ? point >= 11 : 0; set to 1 when
 *     |along| > 100 or |across| > 100.
 * All tables (speed factors / floors per difficulty) and .rodata constants
 * are read from the mirror; 1, 0.5, 0.75, 4, 28, 80, 100 are ROM immediates. */
#include "ai/ai.h"

#define CLOCK     0x801543CCu
#define PATHS     0x8012E5E8u
#define DIFF      0x801543C8u
#define SPD_MUL   0x801161D4u   /* f32[] per difficulty, reversing */
#define SPD_FLOOR 0x801161E4u   /* f32[] per difficulty: speed floor */
#define AI_GAS    0x80153F68u
#define AI_BRAKE  0x80153F48u
#define AI_STEER  0x80153F28u

static s16 next_pt(s16 i, s16 path)
{
    return (s16)pp_call_i(0x800B9338u, "ii", "path_section_next", 2, pp_ai((u32)(s32)i), pp_ai((u32)(s32)path));
}
static u32 pts_of(s16 path) { return LDUW(PATHS + 8 * (u32)(s32)path + 4); }
static void path_search(u32 flag, u32 car, u32 nav)
{
    pp_call_v(0x800E451Cu, "iii", "ai_path_search", 3, pp_ai(flag), pp_ai(car), pp_ai(nav));
}

void ai_drive(u32 car)
{
    u32 nav = PA_RECS + (u32)(s32)LDH(car + 0x7C6) * PA_REC_STRIDE + 0x314;
    path_search(1, car, nav);
    if (LDF(nav + 0xC) <= LDF(nav + 0)) {
        STH(nav + 0x24, next_pt(LDH(nav + 0x24), LDH(nav + 0x28)));
        STF(nav + 0x20, LDF(CLOCK));
        path_search(0, car, nav);
    } else if (LDF(nav + 0) < 0.0f) {
        STH(nav + 0x24, (s16)pp_call_i(0x800DC080u, "ii", "path_point_prev", 2, pp_ai((u32)(s32)LDH(nav + 0x24)),
                                        pp_ai((u32)(s32)LDH(nav + 0x28))));
        path_search(0, car, nav);
    }
    s16 ni = next_pt(LDH(nav + 0x24), LDH(nav + 0x28));
    f32 t = LDF(nav + 0) / LDF(nav + 0xC);
    if (t < 0.0f)
        t = 0.0f;
    else if (1.0f < t)
        t = 1.0f;
    u32 pts = pts_of(LDH(nav + 0x28));
    f32 k = RO_F32(0x80124454u);
    f32 f0 = (f32)LDUB(pts + (u32)(s32)LDH(nav + 0x24) * 8u + 6) * k;
    f32 f1 = (f32)LDUB(pts + (u32)(s32)ni * 8u + 6) * k;
    STF(nav + 0x10, (f1 - f0) * t + f0);
    f32 a = LDF(nav + 4);
    a = 0.0f < a ? a : -a;
    f32 g;
    if (a < RO_F32(0x80124458u))
        g = 1.0f;
    else if (80.0f < a)
        g = RO_F32(0x8012445Cu);
    else
        g = 1.0f - a * a * RO_F32(0x80124460u);
    STF(nav + 0x10, LDF(nav + 0x10) * g);
    if (LDF(nav + 0x10) < 28.0f)
        STF(nav + 0x10, 28.0f);

    /* look-ahead along the selected path */
    s16 sel = LDH(nav + 0x28);
    u32 p = pts_of(sel) + (u32)(s32)LDH(nav + 0x24) * 8u;
    s16 idx = next_pt(LDH(nav + 0x24), sel);
    u32 q = pts_of(LDH(nav + 0x28)) + (u32)(s32)idx * 8u;
    f32 rem = LDF(nav + 0) + 80.0f;
    rem = rem - LDF(nav + 0xC);
    f32 seg = LDF(nav + 0xC);
    while (0.0f < rem) {
        p = q;
        idx = next_pt(idx, LDH(nav + 0x28));
        q = pts_of(LDH(nav + 0x28)) + (u32)(s32)idx * 8u;
        f32 dx = (f32)(LDH(q + 0) - LDH(p + 0));
        f32 dy = (f32)(LDH(q + 2) - LDH(p + 2));
        f32 dz = (f32)(LDH(q + 4) - LDH(p + 4));
        seg = sqrtf(dx * dx + dy * dy + dz * dz);
        rem = rem - seg;
    }
    f32 w;
    if (seg < RO_F32(0x80124464u)) {
        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(5));
        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai(0x50), pp_ai(0xA0), pp_ai(0x80120E50u));
        w = 1.0f;
    } else {
        w = (seg + rem) / seg;
    }
    if (w < 0.0f)
        w = 0.0f;
    else if (1.0f < w)
        w = 1.0f;
    for (u32 c = 0; c < 3; c++)
        STF(nav + 0x14 + 4 * c, (f32)(LDH(q + 2 * c) - LDH(p + 2 * c)) * w + (f32)LDH(p + 2 * c));
    pp_call_v(0x800E398Cu, "i", "ai_steer_target", 1, pp_ai((u32)(s32)LDH(car + 0x7C6)));

    /* throttle law (0x800E5074..0x800E52C4) */
    f32 vy = LDF(car + 0x224);
    f32 s = LDF(nav + 0x10);
    s8 dif = LDB(DIFF);
    if (vy < 0.0f) {
        s = s * LDF(SPD_MUL + 4 * (u32)(s32)dif);
    } else {
        f32 fl = LDF(SPD_FLOOR + 4 * (u32)(s32)dif);
        if (s < fl)
            s = fl;
    }
    s = s * LDF(car + 0x7EC);
    s16 slot = LDH(car + 0x7C6);
    u32 gas = AI_GAS + 4 * (u32)(s32)slot, brake = AI_BRAKE + 4 * (u32)(s32)slot;
    f32 G;
    if (dif < 2 && (LDB(car + 0x488) == 40 || LDB(car + 0x4E4) == 40)) {
        STF(gas, 0.0f);
        G = LDF(gas);
        STF(brake, 0.0f);
    } else {
        f32 vx = LDF(car + 0x220), vz = LDF(car + 0x228);
        f32 want = s * RO_F32(0x80124468u);
        f32 have = sqrtf(vx * vx + vy * vy + vz * vz);
        f32 e = want - have;
        if (want < have)
            e = e * 0.5f;
        STF(gas, LDF(gas) + e * RO_F32(0x8012446Cu));
        G = LDF(gas);
        if (G < -0.75f)
            STF(brake, LDF(brake) - (G + 0.75f) / 4.0f);
        else
            STF(brake, 0.0f);
    }
    if (G < 0.0f) {
        STF(gas, 0.0f);
        G = LDF(gas);
    } else if (1.0f < G) {
        STF(gas, 1.0f);
        G = LDF(gas);
    }
    f32 B = LDF(brake);
    if (B < 0.0f)
        STF(brake, 0.0f);
    else if (1.0f < B)
        STF(brake, 1.0f);
    STF(car + 0x72C, G);
    STF(car + 0x728, LDF(brake));

    /* steering */
    s16 slot2 = LDH(car + 0x7C6);
    STF(nav + 0x14, LDF(nav + 0x14) * (LDF(car + 0x634) * RO_F32(0x80124470u)));
    f32 ang = pp_call_f(0x8008C768u, "ff", "atan2f", 2, pp_af(LDF(nav + 0x1C)), pp_af(LDF(nav + 0x14)));
    f32 c;
    if (ang < 0.0f) {
        c = 0.0f;
    } else {
        f32 pi = RO_F32(0x80124474u);
        c = pi < ang ? pi : ang;
    }
    f32 st = 1.0f - c * RO_F32(0x80124478u);
    STF(AI_STEER + 4 * (u32)(s32)slot2, st);
    STF(car + 0x720, st);
    s32 far = 0;
    if (1.0f < LDF(CLOCK) - LDF(nav + 0x20))
        far = 1;
    if (far)
        STH(car + 0x7E0, (s16)(LDH(nav + 0x24) >= 11));
    else
        STH(car + 0x7E0, 0);
    if (100.0f < fabsf(LDF(nav + 0)) || 100.0f < fabsf(LDF(nav + 4)))
        STH(car + 0x7E0, 1);
}
