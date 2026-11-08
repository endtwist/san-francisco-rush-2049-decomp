/* gamecore/physics/pa_phase_b.c — pipeline phase B, 0x800E23A4 (1688 bytes):
 * tire forces and aerodynamic drag (docs/067).
 *
 *   P = params car+0 (float table), B = basis car+0x2EC
 *   wheel i: 0x800BCEE4(vel car+0x40, angVel car+0x4C, arm P+0x70+12i,
 *            steer car+0x3B0 (front) / 0 (rear), B, road basis car+0x310+0x24i,
 *            tire basis car+0x178+0x24i, tire velocity car+0x94+12i)
 *   front wheels i = 0, 1: 0x800BCBB8(car, tv_i, tb_i, wheel state car+0x430+0x5C i,
 *            torque car+0x3B4[i], tire force car+0x64+12i, susp car+0x5CC[i],
 *            susp[other], P[6+i], P[10], P[12+i], P[16+i], poor traction 0, 1.0)
 *   t = 1 - throttle car+0x3D0: front tire force .z < 0 -> .z *= t
 *   poor = (code[2] in {1,2}) && (code[3] == 1 || code[0] == 2)  (codes s32 car+0x60C)
 *   rear wheels i = 2, 3: as front with P[6+i], P[10], P[12+i], P[16+i], poor
 *   car+0x648 != 0 -> 0x800E1F80(car)
 *   rec = 0x80152818 + slot car+0x7C6 * 0x3B8
 *   wind car+0x58/+0x5C: all codes == 8 and !rec+0x35A:
 *     B[0].x * w * w * 80, B[1].x * w * w * 80 with w = (f32)(s8 [0x80142726]); else 0
 *   s = v.z car+0x48 (- B[2].x * w * 20 unless rec+0x35A)
 *   flags car+0x7D4 & 0x10: base [.rodata 0x801243CC], k = 10; else base 30, k = P[22]
 *   drag car+0x60 = ±(P[23] + base + k*s*s) (negated for s > 0)
 *   gear s16 car+0x3F8: drag *= [0x8011416C + 4*tab[row*13 + type car+8]]
 *     (tab s8 0x8011128C, row = mode car+0x7CC == 2 ? slot + 1 : 0)
 *   rear codes both 1: drag += [0x80114160] * (s8 [0x80142DB0] == 2 ? [0x801243D0] : 1 - slip car+0x5B4) * s
 *   both 2:            drag += [0x80114164] * (... [0x801243D4] ...) * s
 *   else:              drag += [0x80114168] * (s8 [0x80142DB0] == 2 ? 0 : slip) * s
 * Every table / .rodata value is read from the mirror; 1, 10, 20, 30, 80 are
 * ROM immediates. */
#include "physics/physai.h"

static void wheel_frame(u32 car, u32 i, f32 steer)
{
    u32 P = LDUW(car + 0);
    pp_call_v(0x800BCEE4u, "iiifiiii", "contact_frame", 8, pp_ai(car + 0x40), pp_ai(car + 0x4C), pp_ai(P + 0x70 + 12 * i),
              pp_af(steer), pp_ai(car + 0x2EC), pp_ai(car + 0x310 + 0x24 * i), pp_ai(car + 0x178 + 0x24 * i),
              pp_ai(car + 0x94 + 12 * i));
}

static void tire_force(u32 car, u32 i, u32 other, s32 poor)
{
    u32 P = LDUW(car + 0);
    pp_call_v(0x800BCBB8u, "iiiififfffffif", "tire_force", 14, pp_ai(car), pp_ai(car + 0x94 + 12 * i),
              pp_ai(car + 0x178 + 0x24 * i), pp_ai(car + 0x430 + 0x5C * i), pp_af(LDF(car + 0x3B4 + 4 * i)),
              pp_ai(car + 0x64 + 12 * i), pp_af(LDF(car + 0x5CC + 4 * i)), pp_af(LDF(car + 0x5CC + 4 * other)),
              pp_af(LDF(P + 4 * (6 + i))), pp_af(LDF(P + 4 * 10)), pp_af(LDF(P + 4 * (12 + i))),
              pp_af(LDF(P + 4 * (16 + i))), pp_ai((u32)poor), pp_af(1.0f));
}

void phys_phase_b(u32 car)
{
    const u32 code = car + 0x60C;
    wheel_frame(car, 0, LDF(car + 0x3B0));
    wheel_frame(car, 1, LDF(car + 0x3B0));
    wheel_frame(car, 2, 0.0f);
    wheel_frame(car, 3, 0.0f);
    tire_force(car, 0, 1, 0);
    tire_force(car, 1, 0, 0);
    f32 t = 1.0f - LDF(car + 0x3D0);
    if (LDF(car + 0x64 + 8) < 0.0f) STF(car + 0x64 + 8, LDF(car + 0x64 + 8) * t);
    if (LDF(car + 0x70 + 8) < 0.0f) STF(car + 0x70 + 8, LDF(car + 0x70 + 8) * t);
    s32 poor = (LDW(code + 8) == 1 || LDW(code + 8) == 2) && (LDW(code + 12) == 1 || LDW(code + 0) == 2);
    tire_force(car, 2, 3, poor);
    tire_force(car, 3, 2, poor);
    if (LDUW(car + 0x648))
        pp_call_v(0x800E1F80u, "i", "wheel_ground_effects", 1, pp_ai(car));

    u32 rec = PA_RECS + (u32)LDH(car + 0x7C6) * PA_REC_STRIDE;
    if (!LDB(rec + 0x35A) && LDW(code + 0) == 8 && LDW(code + 4) == 8 && LDW(code + 8) == 8 && LDW(code + 12) == 8) {
        STF(car + 0x58, LDF(car + 0x2EC) * (f32)LDB(0x80142726u) * (f32)LDB(0x80142726u) * 80.0f);
        STF(car + 0x5C, LDF(car + 0x2F8) * (f32)LDB(0x80142726u) * (f32)LDB(0x80142726u) * 80.0f);
    } else {
        STF(car + 0x58, 0.0f);
        STF(car + 0x5C, 0.0f);
    }
    f32 s;
    if (!LDB(rec + 0x35A))
        s = LDF(car + 0x48) - LDF(car + 0x304) * (f32)LDB(0x80142726u) * 20.0f;
    else
        s = LDF(car + 0x48);
    f32 base, k;
    u32 P = LDUW(car + 0);
    if (LDUW(car + 0x7D4) & 0x10) {
        base = RO_F32(0x801243CCu);
        k = 10.0f;
    } else {
        base = 30.0f;
        k = LDF(P + 4 * 22);
    }
    if (s > 0.0f)
        STF(car + 0x60, -(LDF(P + 4 * 23) + base + k * s * s));
    else
        STF(car + 0x60, LDF(P + 4 * 23) + base + k * s * s);
    if (LDH(car + 0x3F8)) {
        s32 row = LDB(car + 0x7CC) == 2 ? LDH(car + 0x7C6) + 1 : 0;
        s8 idx = LDB(0x8011128Cu + (u32)row * 13u + LDUB(car + 8));
        STF(car + 0x60, LDF(car + 0x60) * LDF(0x8011416Cu + (u32)(s32)idx * 4u));
    }
    if (LDW(code + 12) == 1 && LDW(code + 8) == 1)
        STF(car + 0x60, LDF(car + 0x60) +
                            LDF(0x80114160u) * (LDB(0x80142DB0u) == 2 ? RO_F32(0x801243D0u) : 1.0f - LDF(car + 0x5B4)) * s);
    else if (LDW(code + 12) == 2 && LDW(code + 8) == 2)
        STF(car + 0x60, LDF(car + 0x60) +
                            LDF(0x80114164u) * (LDB(0x80142DB0u) == 2 ? RO_F32(0x801243D4u) : 1.0f - LDF(car + 0x5B4)) * s);
    else
        STF(car + 0x60, LDF(car + 0x60) + LDF(0x80114168u) * (LDB(0x80142DB0u) == 2 ? 0.0f : LDF(car + 0x5B4)) * s);
}
