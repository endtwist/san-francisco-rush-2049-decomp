/*
 * phys_phase_d — pipeline phase D: steering yaw torque and anti-spin on the yaw accumulator.
 *
 * Skipped when car+0x7D4 & 0x10 is set. Unless both front road codes (car+0x60C,
 * +0x610) are 8 (airborne), the yaw accumulator car+0x140 is reduced by the steer
 * input (car+0x720) times a speed term and s = min(1, car+0x5AC + throttle*0.5):
 * the constant at 0x801243C0 above speed 100, speed*120 below. When driving
 * forward (car+0x48 >= 0) it subtracts lateral velocity * 100 when the sideways
 * velocity and yaw rate agree in sign (car+0x7CA set), or, with car+0x7CA clear and
 * throttle below 0.5, the same scaled by tune +0x24.
 *
 * ROM: 0x800E1AA0 (400 bytes)
 */
#include "physics/physai.h"
#include "records.h"

void phys_phase_d(u32 car)
{
    if (LDW(car + 0x7D4) & 0x10)
        return;
    if (LDW(car + 0x60C) != 8 || LDW(car + 0x610) != 8) {
        f32 s = LDR(Car, car, drag);
        s = s + LDF(car + 0x3D4) * 0.5f;
        if (s > 1.0f)
            s = 1.0f;
        f32 speed = LDF(car + 0x3F0);
        if (speed > 100.0f)
            STF(car + 0x140, LDF(car + 0x140) - LDF(car + 0x720) * RO_F32(0x801243C0u) * s);
        else
            STF(car + 0x140, LDF(car + 0x140) - LDF(car + 0x720) * speed * 120.0f * s);
    }
    if (LDF(car + 0x48) < 0.0f)
        return;
    if (LDH(car + 0x7CA) != 0) {
        if (LDF(car + 0x40) * LDF(car + 0x50) > 0.0f)
            STF(car + 0x140, LDF(car + 0x140) - LDF(car + 0x40) * 100.0f);
    } else if (LDF(car + 0x40) * LDF(car + 0x50) > 0.0f && LDF(car + 0x3D4) < 0.5f) {
        STF(car + 0x140, LDF(car + 0x140) - LDF(car + 0x40) * 100.0f * LDF(LDUW(car + 4) + 0x24));
    }
}
