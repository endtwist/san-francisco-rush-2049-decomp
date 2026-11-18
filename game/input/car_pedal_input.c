/*
 * car_pedal_input — turns the player's controls into throttle and brake amounts.
 *
 * st is the car state, in is the player's input record. Both amounts are 0 while controls are frozen (0x8013FECB).
 * Each of throttle (st+0x72C) and brake (st+0x728) comes from its binding (map slot 0 and 1): a stick kind (19 or 25)
 * reads the stick Y axis (brake is the negated Y with a dead zone), kinds 21 and 22 read the analog trigger bytes of the
 * pad record (+12, +13), anything else is a button mask tested against the held buttons (0x8013FED0), giving 0 or 1.
 * Map slot 5 is the reverse button and forces the throttle to 1. The no_brake flag (0x8013F2FC) forces the brake to 0.
 * Both values are rounded to steps of 1/15.
 *
 * ROM: 0x800E6460 (956 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "input/pad_homes.h"

void car_pedal_input(Car *st, const PlayerRec *in);

void car_pedal_input(Car *st, const PlayerRec *in)
{
    f32 q;
    s32 pad = in->port;
    if (race_over.unk_0_0 != 0) {
        st->gas = 0.0f;
        st->brake_728 = 0.0f;
        return;
    }
    if (in->gas == 19 || in->gas == 25) {
        st->gas = fstick[NAT_IDX(pad, 4)].unk_4;
        if (st->gas < 0.0f) {
            st->gas = 0.0f;
        }
    } else if (in->gas == 21) {
        st->gas = (f32)(u32)pads[NAT_IDX(pad, 4)].throttle / 255.0f;
    } else if (in->gas == 22) {
        st->gas = (f32)(u32)pads[NAT_IDX(pad, 4)].brake / 255.0f;
    } else if (pad_buttons_cur(pad) & in->gas) {
        st->gas = 1.0f;
    } else {
        st->gas = 0.0f;
    }
    if (pad_buttons_cur(pad) & in->reverse) {
        st->gas = 1.0f;
    }
    if (no_brake != 0) {
        st->brake_728 = 0.0f;
    } else if (in->brake == 19 || in->brake == 25) {
        st->brake_728 = -fstick[NAT_IDX(pad, 4)].unk_4;
        if (st->brake_728 < brake_min) {
            st->brake_728 = 0.0f;
        }
    } else if (in->brake == 21) {
        st->brake_728 = (f32)(u32)pads[NAT_IDX(pad, 4)].throttle / 255.0f;
    } else if (in->brake == 22) {
        st->brake_728 = (f32)(u32)pads[NAT_IDX(pad, 4)].brake / 255.0f;
    } else if (pad_buttons_cur(pad) & in->brake) {
        st->brake_728 = 1.0f;
    } else {
        st->brake_728 = 0.0f;
    }
    if (st->gas * 15.0f < 0.0f) {
        q = st->gas * 15.0f - 0.5f;
    } else {
        q = st->gas * 15.0f + 0.5f;
    }
    st->gas = (f32)pp_f2i_s32(q) / (f32)15;
    if (st->brake_728 * 15.0f < 0.0f) {
        q = st->brake_728 * 15.0f - 0.5f;
    } else {
        q = st->brake_728 * 15.0f + 0.5f;
    }
    st->brake_728 = (f32)pp_f2i_s32(q) / (f32)15;
}

PPRet pp_thunk_car_pedal_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_pedal_input((Car *)nat_ptr(a[0].v.i), (const PlayerRec *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_car_pedal_input = { "car_pedal_input", 0x800E6460u, "ii", 'v', 32, pp_thunk_car_pedal_input, 'g' };
