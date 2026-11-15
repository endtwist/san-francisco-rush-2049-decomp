/* gamecore/physics/pa_phase_c.c — pipeline phase C, 0x800E1C30 (848 bytes):
 * total body force (docs/067).
 *
 *   car+0x5A9 (no-thrust flag): t = (tire_force[2].z + tire_force[3].z) * 0.5
 *     (tire forces: float[4][3] at car+0x64); if t > 0, per rear wheel w = 2, 3:
 *     road code (+0x618 for w=2, +0x614 for w=3) == 8 (airborne) -> its .z = 0,
 *     else .z = .z * b + t * (1 - b), b = params(car+4)+0 (blend).
 *   force car+0x10 = tf[0] + tf[1], then += tf[2], += tf[3].
 *   world gravity car+0x2D4: .y = mass car+0x5C0 * g [0x80142764] * -1;
 *     if gear s16 car+0x3F8 != 0 and pos.x car+0x230 <= prev.x car+0x23C:
 *     .y *= scale [0x80114178 + 4*row_tab[row*13 + car type +8]], row_tab
 *     0x8011128C (s8), row = (car+0x7CC mode == 2) ? player car+0x7C6 + 1 : 0.
 *   0x800A61B0(world gravity, car+0x208, basis car+0x2EC)   (to car frame)
 *   force += gravity car+0x208; force += drag car+0x58;
 *   body = bf[0] + bf[1] (+bf[2] +bf[3]) of float[4][3] car+0xC4 (stack temp)
 *   car+0x650 = |body| (0x8008B3C8); force += body; force += car+0x124.
 * Tables and g are data in the mirror. */
#include "physics/physai.h"

static void vadd_to(u32 dst, u32 a)            /* dst = a + dst (ROM operand order) */
{
    for (u32 i = 0; i < 3; i++) STF(dst + 4 * i, LDF(a + 4 * i) + LDF(dst + 4 * i));
}

static void rear_blend(u32 car, u32 wz, u32 code, f32 t)
{
    if (LDW(code) == 8) {
        STF(wz, 0.0f);
    } else {
        f32 b = LDF(LDUW(car + 4) + 0);
        STF(wz, LDF(wz) * b + t * (1.0f - b));
    }
}

void phys_phase_c(u32 car)
{
    PP_FRAME(fp, 16);
    const u32 tf = car + 0x64, f = car + 0x10, bf = car + 0xC4;
    if (LDB(car + 0x5A9)) {
        f32 t = (LDF(tf + 2 * 12 + 8) + LDF(tf + 3 * 12 + 8)) * 0.5f;
        if (t > 0.0f) {
            rear_blend(car, tf + 2 * 12 + 8, car + 0x618, t);
            rear_blend(car, tf + 3 * 12 + 8, car + 0x614, t);
        }
    }
    for (u32 i = 0; i < 3; i++) STF(f + 4 * i, LDF(tf + 4 * i) + LDF(tf + 12 + 4 * i));
    vadd_to(f, tf + 24);
    vadd_to(f, tf + 36);
    STF(car + 0x2D8, LDF(car + 0x5C0) * LDF(0x80142764u) * -1.0f);
    if (LDH(car + 0x3F8) != 0 && LDF(car + 0x230) <= LDF(car + 0x23C)) {
        s32 row = LDB(car + 0x7CC) == 2 ? LDH(car + 0x7C6) + 1 : 0;
        s8 k = LDB(0x8011128Cu + (u32)row * 13u + LDUB(car + 8));
        STF(car + 0x2D8, LDF(car + 0x2D8) * LDF(0x80114178u + (u32)(s32)k * 4u));
    }
    pp_call_v(0x800A61B0u, "iii", "vec_to_car_frame", 3, pp_ai(car + 0x2D4), pp_ai(car + 0x208), pp_ai(car + 0x2EC));
    vadd_to(f, car + 0x208);
    vadd_to(f, car + 0x58);
    for (u32 i = 0; i < 3; i++) STF(fp + 4 * i, LDF(bf + 4 * i) + LDF(bf + 12 + 4 * i));
    vadd_to(fp, bf + 24);
    vadd_to(fp, bf + 36);
    STF(car + 0x650, pp_call_f(0x8008B3C8u, "i", "vec3_mag", 1, pp_ai(fp)));
    vadd_to(f, fp);
    vadd_to(f, car + 0x124);
}
