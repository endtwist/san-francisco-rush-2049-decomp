/*
 * ai_drive — the per-step driver for one AI car: path following, target
 * speed, throttle/brake and steering.
 *
 * Runs the path search on the car's navigation record (the record of the
 * car's slot at car+0x7C6, +0x314), advances to the next or previous path
 * point when the car has passed the end of its segment, and sets the target
 * speed (nav+0x10) from the speed flags of the two bounding points, reduced
 * for a large sideways offset and floored at 28. A look-ahead of 80 units
 * along the path gives the target point (nav+0x14), which ai_steer_target
 * then turns into a steering target. The throttle law compares the target
 * speed (scaled per difficulty, 0x801543C8; reversing uses a separate
 * factor table, forward travel a per-difficulty floor) with the car's
 * speed: gas (0x80153F68[slot], car+0x72C) integrates the error, brake
 * (0x80153F48[slot], car+0x728) takes over below -0.75, both clamped to
 * [0,1]. Steering (0x80153F28[slot], car+0x720) is 1 minus the target
 * heading angle scaled by a constant. car+0x7E0 is set when the car has
 * been off the path for over a second at point 11 or later, or is more
 * than 100 units along/across from it. A segment shorter than a constant
 * prints a debug message. The speed tables and constants are read from
 * the mirror; 28, 80, 100 and 0.75 are ROM immediates.
 *
 * ROM: 0x800E4B58 (2268 bytes)
 */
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
