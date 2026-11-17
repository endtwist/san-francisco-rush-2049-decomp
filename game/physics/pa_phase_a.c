/*
 * phys_phase_a — pipeline phase A: wheel and suspension pass.
 *
 * Zeroes the four body forces (car+0xC4), runs the wheel pre-pass, then for each
 * wheel calls wheel_force with the tire world position (car+0x244+12i) to get the
 * road point. Compression car+0x5CC[i] = tire compression car+0x5DC[i] - road y;
 * car+0x5EC[i] (height) = -compression, the last value kept for the air velocity;
 * compression is clamped to [-3, 3] and the tire compression stored as max(0,
 * compression). A negative compression marks the wheel airborne (visual code 8
 * and road code 8). The air velocity car+0x5FC[i] is the height change times
 * 1/dt (car+0x638), clamped to [-40, 40]. Ends with the car-car contact test
 * (phase A tail).
 * The frame is the ROM's: the road point sits at sp+0xA8 and the two stack
 * arguments of wheel_force (basis, wheel) at sp+0x10 and +0x14.
 *
 * ROM: 0x800CF06C (548 bytes)
 */
#include "physics/physai.h"

void phys_phase_a(u32 car)
{
    PP_FRAME(fp, 0xC0);
    const u32 out = fp + 0xA8;
    for (u32 k = 0; k < 12; k++) STF(car + 0xC4 + 4 * k, 0.0f);
    pp_call_v(0x800C6404u, "i", "wheel_pre_pass", 1, pp_ai(car));
    STW(car + 0x648, 0);
    for (s32 i = 0; i < 4; i++) {
        u32 u = (u32)i;
        STW(fp + 0x10, (s32)(car + 0x310 + 0x24 * u));
        STW(fp + 0x14, i);
        pp_call_v(0x800C6AA0u, "iiiiii", "wheel_force", 6, pp_ai(car), pp_ai(car + 0x244 + 12 * u), pp_ai(out),
                  pp_ai(car + 0x60C + 4 * u), pp_ai(car + 0x310 + 0x24 * u), pp_ai(u));
        f32 last = LDF(car + 0x5EC + 4 * u);
        STF(car + 0x5CC + 4 * u, LDF(car + 0x5DC + 4 * u) - LDF(out + 4));
        STF(car + 0x5EC + 4 * u, -LDF(car + 0x5CC + 4 * u));
        if (LDF(car + 0x5CC + 4 * u) > 3.0f)
            STF(car + 0x5CC + 4 * u, 3.0f);
        else if (LDF(car + 0x5CC + 4 * u) < -3.0f)
            STF(car + 0x5CC + 4 * u, -3.0f);
        f32 c = LDF(car + 0x5CC + 4 * u);
        STF(car + 0x5DC + 4 * u, c < 0.0f ? 0.0f : c);
        if (LDF(car + 0x5CC + 4 * u) < 0.0f) {
            pp_st_u16(car + 0x61C + 2 * u, 8);
            STW(car + 0x60C + 4 * u, 8);
        }
        STF(car + 0x5FC + 4 * u, (LDF(car + 0x5EC + 4 * u) - last) * LDF(car + 0x638));
        if (LDF(car + 0x5FC + 4 * u) < -40.0f)
            STF(car + 0x5FC + 4 * u, -40.0f);
        else if (LDF(car + 0x5FC + 4 * u) > 40.0f)
            STF(car + 0x5FC + 4 * u, 40.0f);
    }
    pp_call_v(0x800CED3Cu, "i", "phase_a_tail", 1, pp_ai(car));
}
