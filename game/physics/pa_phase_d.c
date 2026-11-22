/*
 * phys_phase_d — pipeline phase D: steering yaw torque and anti-spin on the yaw accumulator.
 *
 * Skipped when Car.flags & 0x10 is set. Unless both front road codes (roadcode_0, roadcode_1)
 * are 8 (airborne), the yaw accumulator (CENTERMOMENT_y) is reduced by the steer
 * input times a speed term and s = min(1, drag + brake * 0.5):
 * the constant phys_yaw_gain_fast above speed 100, speed*120 below. When driving
 * forward (V_z >= 0) it subtracts lateral velocity * 100 when the sideways
 * velocity and yaw rate agree in sign (s7CA set), or, with s7CA clear and
 * the pedal below 0.5, the same scaled by the tuning's drift gain.
 *
 * ROM: 0x800E1AA0 (400 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "physics/physai.h"

void phys_phase_d(Car *car);

/* phys_phase_d @ 0x800E1AA0 */
void phys_phase_d(Car *car)
{
    if (car->flags & 0x10)
        return;
    if (car->roadcode_0_60C != 8 || car->roadcode_1_610 != 8) {
        f32 s = car->drag;
        f32 speed;

        s = s + car->brake_3D4 * 0.5f;
        if (s > 1.0f)
            s = 1.0f;
        speed = car->magvel_3F0;
        if (speed > 100.0f)
            car->CENTERMOMENT_y = car->CENTERMOMENT_y - car->steer * phys_yaw_gain_fast * s;
        else
            car->CENTERMOMENT_y = car->CENTERMOMENT_y - car->steer * speed * 120.0f * s;
    }
    if (car->V_z_48 < 0.0f)
        return;
    if (car->s7CA != 0) {
        if (car->V_x_40 * car->W_y_50 > 0.0f)
            car->CENTERMOMENT_y = car->CENTERMOMENT_y - car->V_x_40 * 100.0f;
    } else if (car->V_x_40 * car->W_y_50 > 0.0f && car->brake_3D4 < 0.5f) {
        car->CENTERMOMENT_y = car->CENTERMOMENT_y - car->V_x_40 * 100.0f * car->params->drift_gain;
    }
}

PPRet pp_thunk_phys_phase_d(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    phys_phase_d((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_phys_phase_d = { "antispin", 0x800E1AA0u, "i", 'v', 32, pp_thunk_phys_phase_d, 'h' };
