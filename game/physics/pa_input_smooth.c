/*
 * phys_input_smooth — computes the engine torque from the torque curve.
 *
 * Called from the pre-phase. Engine angular speed (car+0x408) times a constant
 * becomes an rpm, and with the throttle (car+0x3D0 times 128, or 0 when
 * car+0x640 is set) is passed to enginetorque with car+0x40C; the result goes to
 * car+0x404. The scale constant differs for car+0x640 set, reverse (gear
 * car+0x3F4 < 0) and forward (0x801243E0, E4, E8). Torque is multiplied by 1.5 when
 * both rear road codes (car+0x614, +0x618) are 1 or 2, and by the constant at
 * 0x801243EC when car+0xA is set and the gear is not 4. No smoothing of input
 * happens here.
 *
 * ROM: 0x800E2F00 (428 bytes)
 */
#include "physics/physai.h"

static f32 torque(u32 car, f32 k, s32 thr)
{
    s16 rpm = (s16)pp_f2i_s32(LDF(car + 0x408) * k);
    return (f32)(s16)pp_call_i(0x800E2D18u, "iiii", "enginetorque", 4, pp_ai(car), pp_ai((u32)(s32)rpm),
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
