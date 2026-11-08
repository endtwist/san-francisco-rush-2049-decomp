/* gamecore/physics/pa_phase_d.c — pipeline phase D, 0x800E1AA0 (400 bytes):
 * yaw assist / anti-spin torque on the yaw accumulator car+0x140 (docs/067).
 *
 * Skipped when car flags +0x7D4 & 0x10. Unless both front wheel codes
 * (+0x60C, +0x610) are 8 (airborne):
 *   s = min(1, car+0x5AC + throttle car+0x3D4 * 0.5)
 *   speed car+0x3F0 > 100: yaw -= steer car+0x720 * [.rodata 0x801243C0] * s
 *   else                 : yaw -= steer * speed * 120 * s
 * Then, moving forward (velLocal.z car+0x48 >= 0, i.e. not < 0):
 *   car+0x7CA != 0 : if velLocal.x * yawRate (+0x40 * +0x50) > 0: yaw -= vx*100
 *   else           : if vx*yawRate > 0 && throttle < 0.5:
 *                      yaw -= vx * 100 * tune(car+4)+0x24
 * (the upstream transcription had the regimes, the airborne test and the
 *  car+0x7CA branch inverted; all literals are ROM immediates.) */
#include "physics/physai.h"

void phys_phase_d(u32 car)
{
    if (LDW(car + 0x7D4) & 0x10)
        return;
    if (LDW(car + 0x60C) != 8 || LDW(car + 0x610) != 8) {
        f32 s = LDF(car + 0x5AC);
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
