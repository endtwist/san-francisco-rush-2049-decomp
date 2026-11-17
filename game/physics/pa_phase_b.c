/*
 * phys_phase_b — pipeline phase B: tire forces and aerodynamic drag.
 *
 * For each wheel it builds a contact frame (wheel_contact_frame_build, with the steer angle
 * car+0x3B0 for the front wheels and 0 for the rear) and then a tire force
 * (tire_force) into car+0x64+12i; the two front forces' z is scaled by
 * 1 - throttle when negative. "Poor traction" for the rear wheels is derived from the
 * road codes (car+0x60C). If car+0x648 is set it calls surface_push_apply.
 * Wind (car+0x58, +0x5C) is applied only when all four road codes are 8 (airborne)
 * and the record flag +0x35A is clear. The drag force car+0x60 is
 * +-(P[23] + base + k*s*s) with s the forward speed (car+0x48) less a wind term,
 * negated for s > 0 (base and k depend on car+0x7D4 & 0x10), scaled by a per-car
 * gear table when car+0x3F8 is set, and then added to by a road-code dependent
 * term with the slip car+0x5B4. All tables and constants come from the mirror;
 * 1, 10, 20, 30 and 80 are ROM immediates.
 *
 * ROM: 0x800E23A4 (1688 bytes)
 */
#include "physics/physai.h"

static void wheel_frame(u32 car, u32 i, f32 steer)
{
    u32 P = LDUW(car + 0);
    pp_call_v(0x800BCEE4u, "iiifiiii", "wheel_contact_frame_build", 8, pp_ai(car + 0x40), pp_ai(car + 0x4C), pp_ai(P + 0x70 + 12 * i),
              pp_af(steer), pp_ai(car + 0x2EC), pp_ai(car + 0x310 + 0x24 * i), pp_ai(car + 0x178 + 0x24 * i),
              pp_ai(car + 0x94 + 12 * i));
}

static void tire_force(u32 car, u32 i, u32 other, s32 poor)
{
    u32 P = LDUW(car + 0);
    pp_call_v(0x800BCBB8u, "iiiififfffffif", "tire_force_calc", 14, pp_ai(car), pp_ai(car + 0x94 + 12 * i),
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
        pp_call_v(0x800E1F80u, "i", "surface_push_apply", 1, pp_ai(car));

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
