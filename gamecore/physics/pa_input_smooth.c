/* gamecore/physics/pa_input_smooth.c — 0x800E2F00 (428 bytes): engine
 * torque from the torque curve, called from the pre-phase 0x800E32CC
 * (docs/067). Was "car_input_smooth" (a GC_STUB with a ROM seam).
 *
 *   rpm = engine angular velocity car+0x408 * k (rad/s -> rpm; k = .rodata
 *         0x801243E0 / 0x801243E4 / 0x801243E8 per branch, read from the mirror)
 *   torque car+0x404 = (s16) 0x800E2D18(car, (s16)rpm, (s16)(thr*128), car+0x40C)
 *     airborne/flag car+0x640 != 0 : throttle index 0 (0x801243E0)
 *     gear car+0x3F4 < 0 (reverse) : thr = car+0x3D0         (0x801243E4)
 *     otherwise                    : thr = car+0x3D0         (0x801243E8)
 *   both rear wheel codes car+0x614 / +0x618 in {1, 2}: torque *= 1.5
 *   car+0xA != 0 && gear != 4: torque *= .rodata 0x801243EC */
#include "physics/physai.h"

static f32 torque(u32 car, f32 k, s32 thr)
{
    s16 rpm = (s16)pp_f2i_s32(LDF(car + 0x408) * k);
    return (f32)(s16)pp_call_i(0x800E2D18u, "iiii", "torque_curve", 4, pp_ai(car), pp_ai((u32)(s32)rpm),
                               pp_ai((u32)(s32)(s16)thr), pp_ai((u32)LDW(car + 0x40C)));
}

void phys_input_smooth(u32 car)
{
    if (LDB(car + 0x640) != 0)
        STF(car + 0x404, torque(car, RO_F32(0x801243E0u), 0));
    else if (LDH(car + 0x3F4) < 0)
        STF(car + 0x404, torque(car, RO_F32(0x801243E4u), pp_f2i_s32(LDF(car + 0x3D0) * 128.0f)));
    else
        STF(car + 0x404, torque(car, RO_F32(0x801243E8u), pp_f2i_s32(LDF(car + 0x3D0) * 128.0f)));
    s32 w0 = LDW(car + 0x614), w1 = LDW(car + 0x618);
    if ((w0 == 1 || w0 == 2) && (w1 == 1 || w1 == 2))
        STF(car + 0x404, LDF(car + 0x404) * 1.5f);
    if (LDB(car + 0xA) != 0 && LDH(car + 0x3F4) != 4)
        STF(car + 0x404, LDF(car + 0x404) * RO_F32(0x801243ECu));
}
