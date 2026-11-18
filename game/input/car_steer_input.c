/*
 * car_steer_input — turns the stick X axis into the car's steering value.
 *
 * st is the car state, in the player's input record. Steering (st+0x720) is 0 while controls are frozen
 * (freeze_ctrl 0x8013FECB). Otherwise the stick X of the player's pad is taken from 0x80140620 and, when the
 * steering binding (map slot 2) is the stick-with-dead-zone kind (25), a dead zone is cut out of it; for any other
 * kind the value is cubed (|x| * |x| * x). The result is rounded to steps of 1/127, only replaces the previous
 * steering when it changed by more than the two thresholds at 0x801244A4 / 0x801244A8, and is negated when the
 * mirror flags (0x80151AD8, 0x80140A04, 0x8013F1D9) call for it.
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
    if (race_over.unk_0_0 != 0) {
        st->steer = 0.0f;
        return;
    }
    x = pad_stick_x(in->port);
    prev = st->steer;
    if (in->steer == 25) {
        if (x < steer_k.unk_0) {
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
    if ((mirror_a != 0 || mirror_b.unk_0_0 != 0) && (mirror_a == 0 || mirror_b.unk_0_0 == 0 || mirror_c != 0)) {
        prev = -prev;
    }
    st->steer = prev;
}

PPRet pp_thunk_car_steer_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_steer_input((Car *)nat_ptr(a[0].v.i), (const PlayerRec *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_car_steer_input = { "car_steer_input", 0x800E627Cu, "ii", 'v', 32, pp_thunk_car_steer_input, 'g' };
