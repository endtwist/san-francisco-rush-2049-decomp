/* gamecore/physics/pa_phase_a.c — pipeline phase A, 0x800CF06C (548 bytes):
 * wheel / suspension pass (docs/067).
 *
 *   body forces float[4][3] car+0xC4 = 0
 *   0x800C6404(car)            wheel pre-pass (road contact per wheel)
 *   car+0x648 = 0
 *   wheel i = 0..3:
 *     0x800C6AA0(car, tire world car+0x244+12i, &out (stack vec3),
 *                road code car+0x60C+4i, road basis car+0x310+0x24i, i)
 *     last = height car+0x5EC[i]
 *     comp car+0x5CC[i] = tire compression car+0x5DC[i] - out.y
 *     height[i] = -comp
 *     comp clamped to [-3, 3]
 *     tire compression[i] = comp < 0 ? 0 : comp
 *     comp < 0: visual code u16 car+0x61C[i] = 8, road code s32 [i] = 8
 *     air velocity car+0x5FC[i] = (height[i] - last) * 1/dt car+0x638,
 *       clamped to [-40, 40]
 *   0x800CED3C(car)            phase A tail (contact frames)
 * Literals 3, 40 are ROM immediates. The upstream transcription had the
 * height / compression roles mixed (car_pipeline.c, removed).
 * Frame (ROM, addiu sp,-0xC0): the road point out is at sp+0xA8 and the
 * stack argument words of 0x800C6AA0 (basis, wheel) at sp+0x10/+0x14, which
 * the callee reads from memory (see pa_wheel_force.c). */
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
