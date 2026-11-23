/*
 * car_steer_input — turns the stick X axis into the car's steering value.
 *
 * st is the car state, in the player's input record. Steering (st+0x720) is 0 while controls are frozen
 * (freeze_ctrl race_over). Otherwise the stick X of the player's pad is taken from pad_sticks and, when the
 * steering binding (map slot 2) is the stick-with-dead-zone kind (25), a dead zone is cut out of it; for any other
 * kind the value is cubed (|x| * |x| * x). The result is rounded to steps of 1/127, only replaces the previous
 * steering when it changed by more than the two thresholds at 0x801244A4 / 0x801244A8, and is negated when the
 * mirror flags (mirror_a, mirror_b, mirror_c) call for it.
 *
 * ROM: 0x800E627C (484 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "input/pad_homes.h"

void car_steer_input(Car *st, const PlayerRec *in);

void car_steer_input(Car *st, const PlayerRec *in)
{
    f32 x;
    f32 q;
    f32 d;
    f32 prev;
    if (race_over.flag != 0) {
        st->steer = 0.0f;
        return;
    }
    x = pad_stick_x(in->port);
    prev = st->steer;
    if (in->steer == 25) {
        if (x < steer_k.deadzone_low) {
            f32 c = steer_k.deadzone_low_shift;
            x = x + c;
        } else if (steer_k.deadzone_high < x) {
            x = x - steer_k.deadzone_high;
        } else {
            x = (f32)0.0;
        }
    } else {
        x = ((x >= 0.0f ? x : -x) * (x >= 0.0f ? x : -x)) * x;
    }
    q = x * 127.0f;
    x = (f32)pp_f2i_s32(q < 0.0f ? q - 0.5f : q + 0.5f) / (f32)127;
    d = x - prev;
    if (steer_k.change_up < d) {
        prev = x;
    } else if (d < steer_k.change_down) {
        prev = x;
    }
    if ((mirror_a != 0 || mirror_b.mirrored != 0) && (mirror_a == 0 || mirror_b.mirrored == 0 || mirror_c != 0)) {
        prev = -prev;
    }
    st->steer = prev;
}
