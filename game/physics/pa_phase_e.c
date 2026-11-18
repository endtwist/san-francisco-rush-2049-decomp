/*
 * phys_phase_e — pipeline phase E: sums the torque on the car.
 *
 * Clears the torque at car+0x1C and adds force x arm for each wheel: the four tire
 * forces (car+0x64) with the arm's y raised by the suspension compression, then the
 * four body forces (car+0xC4) with arm y = 0. The arms are the table at
 * params+0x70. When car+0x7D4 & 0x10 is clear, all four wheel heights exceed 5 and
 * game_mode is not 6, car+0x3F8 is set from car+0x731; if set and the car's record
 * (0x80152818 + slot*0x3B8) has a model pointer at +0x380, a pitch and roll term
 * (model +0x14 and +0x10 times car+0x5B8 and speed, with the sign flipped by the byte
 * at 0x80140A04) is added. Otherwise car+0x3F8 is cleared. car+0x13C is added last.
 *
 * ROM: 0x800E15A0 (1280 bytes)
 */
#include "physics/physai.h"
#include "state.h"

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
        LDF(car + 0x5F8) > 5.0f && LD(g_game_mode) != 6) {
        STH(car + 0x3F8, LDB(car + 0x731) ? 1 : 0);
        if (LDH(car + 0x3F8)) {
            u32 rec = PA_RECS + (u32)LDH(car + 0x7C6) * PA_REC_STRIDE;
            u32 m = LDUW(rec + 0x380);
            if (m) {
                f32 g = LDF(car + 0x5B8), k = LDF(car + 0x3F0);
                STF(car + 0x1C, LDF(car + 0x1C) - LDF(m + 0x14) * g * k);
                s32 sign = LD(mirror_b) ? -1 : 1;
                STF(car + 0x24, LDF(car + 0x24) + LDF(LDUW(rec + 0x380) + 0x10) * g * k * (f32)sign);
            }
        }
    } else {
        STH(car + 0x3F8, 0);
    }
    for (u32 k = 0; k < 3; k++) STF(car + 0x1C + 4 * k, LDF(car + 0x1C + 4 * k) + LDF(car + 0x13C + 4 * k));
}
