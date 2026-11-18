/*
 * phys_phase_c — pipeline phase C: total body force.
 *
 * If the no-thrust flag car+0x5A9 is set and the mean of the two rear tire forces'
 * z is positive, each rear wheel's z is blended toward it (zeroed when that wheel's
 * road code is 8). The force car+0x10 is then the sum of the four tire forces plus
 * gravity, drag (car+0x58) and the summed body forces (whose length goes to
 * car+0x650) and car+0x124. Gravity is mass (car+0x5C0) times force_scale
 * (0x80142764) down the world y axis, scaled through a per-car table when the gear
 * car+0x3F8 is nonzero and the car is moving in -x, then taken into the car's frame
 * (car+0x2EC) at car+0x208.
 *
 * ROM: 0x800E1C30 (848 bytes)
 */
#include "physics/physai.h"
#include "rom_calls.h"
#include "state.h"
#include "records.h"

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
    STR(Car, car, gravity_y, LDR(Car, car, mass_scale) * LD(g_force_scale) * -1.0f);
    if (LDH(car + 0x3F8) != 0 && LDF(car + 0x230) <= LDF(car + 0x23C)) {
        s32 row = LDB(car + 0x7CC) == 2 ? LDH(car + 0x7C6) + 1 : 0;
        s8 k = LDB(0x8011128Cu + (u32)row * 13u + LDUB(car + 8));
        STR(Car, car, gravity_y, LDR(Car, car, gravity_y) * LDF(0x80114178u + (u32)(s32)k * 4u));
    }
    mat3_mul_vec3(car + 0x2D4, car + 0x208, car + 0x2EC);
    vadd_to(f, car + 0x208);
    vadd_to(f, car + 0x58);
    for (u32 i = 0; i < 3; i++) STF(fp + 4 * i, LDF(bf + 4 * i) + LDF(bf + 12 + 4 * i));
    vadd_to(fp, bf + 24);
    vadd_to(fp, bf + 36);
    STR(Car, car, vec_length, pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(fp)));
    vadd_to(f, fp);
    vadd_to(f, car + 0x124);
}
