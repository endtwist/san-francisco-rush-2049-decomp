/*
 * controls — copies the player's inputs into the car model and derives the
 * braking torques.
 *
 * Sets dt from the model time and 1/dt, the steering angle as steer gain *
 * wheel input, the clutch and the throttle (zero while the car is place
 * locked) and the brake. While 0x80152718 or the lock is set the brake is
 * 0.7 with no throttle and the clutch engaged; while 0x8013FECB is set it
 * is 0.33 likewise; a brake above 0.99 becomes 1.0. The commanded gear is
 * the input gear (also the current gear without automatic transmission);
 * a negative flags word forces neutral, clutch in and full brake. For each
 * tyre the brake torque is -brake gain * brake * a roll-off factor that is
 * 0 below |angular velocity| 2, grows by 0.05 per unit and saturates at
 * +/-1 from 10.
 *
 * ROM: 0x800E3430 (756 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include <assert.h>

void controls(Car *car);

void controls(Car *car)
{
    const CarData *data;
    f32 *torque[4]    = { &car->torque_0, &car->torque_1, &car->torque_2, &car->torque_3 };
    f32 *brakegain[4] = { &car->brakegain_0, &car->brakegain_1, &car->brakegain_2, &car->brakegain_3 };
    f32 *angvel[4]    = { &car->tire0_angvel, &car->tire1_angvel, &car->tire2_angvel, &car->tire3_angvel };
    s32 i;

    assert(car->slot_7C6 >= 0 && car->slot_7C6 < 6);   /* game_car has 6 entries (audit rule R6) */
    data = &game_car[car->slot_7C6];
    car->dt_634_ = car->fastin_modeltime;
    car->idt_638_ = 1.0f / car->dt_634_;
    car->steerangle = car->steergain * car->steer;
    car->clutch = car->mainin_clutch;
    if (data->place_locked_EF == 1)
        car->throttle = 0.0f;
    else
        car->throttle = car->gas;
    if (race_over_b || data->place_locked_EF) {
        car->brake_3D4 = 0.7f;
        car->throttle = 0.0f;
        car->clutch = 1.0f;
    } else if (race_over.unk_0_0) {
        car->brake_3D4 = 0.33f;
        car->throttle = 0.0f;
        car->clutch = 1.0f;
    } else {
        car->brake_3D4 = car->brake_728;
    }
    if (car->brake_3D4 > 0.99f)
        car->brake_3D4 = 1.0f;
    if (!car->autotrans) {
        car->gear_3F4 = car->gear_730;
        car->commandgear = car->gear_3F4;
    } else {
        car->commandgear = car->gear_730;
    }
    if (car->fastin_lasttime < 0) {
        car->commandgear = 0;
        car->gear_3F4 = 0;
        car->clutch = 1.0f;
        car->brake_3D4 = 1.0f;
    }
    for (i = 0; i < 4; i++) {
        f32 w = *angvel[i];
        f32 rolloff;
        if (w > 0.0f) {
            if (w < 10.0f)
                rolloff = w < 2.0f ? 0.0f : w * 0.05f;
            else
                rolloff = 1.0f;
        } else {
            if (w > -10.0f)
                rolloff = w > -2.0f ? 0.0f : w * 0.05f;
            else
                rolloff = -1.0f;
        }
        *torque[i] = (-*brakegain[i] * car->brake_3D4) * rolloff;
    }
}

PPRet pp_thunk_controls(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    controls((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_controls = { "controls", 0x800E3430u, "i", 'v', 32, pp_thunk_controls, 'g' };
