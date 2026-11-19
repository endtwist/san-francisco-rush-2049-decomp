/*
 * car_controls — per-frame car control update from the players' bindings.
 *
 * For each of the num_humans player records (0x8014A118) with a car (0x8014A250 + 2056 * car), unless the walker is disabled
 * (0x801170FC) or game state bit 8 is set, it runs car_pedal_input, car_steer_input and car_manual_gear_update, then sets the
 * car's byte +0x731 (map slot 9 held, off in race kind 2 or when frozen) and +0x732 (map slot 6 pressed this frame, off in race
 * kind 6 or when frozen). car_manual_gear_update (ROM 0x800E6AE8) is the gear step: reverse button forces gear -1, the gear
 * down/up buttons (map slots 4, 3) step within 1..4, and leaving reverse or gear 0 picks a gear from the car's speed
 * (thresholds 0x33, 0x51, 0x6F of speed / 4). car_steer_input and car_pedal_input here are static copies of the ports in
 * car_steer_input.c and car_pedal_input.c.
 *
 * ROM: 0x800E681C (716 bytes)  car_controls
 * ROM: 0x800E6AE8 (8 bytes)  car_manual_gear_update (called from car_controls)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "input/pad_homes.h"

static void steer_input(Car *st, const PlayerRec *in);
static void pedal_input(Car *st, const PlayerRec *in);
void car_controls(void);
static void manual_gear_update(Car *st, const PlayerRec *in);

#define NCARS ((s32)(sizeof cars / sizeof cars[0]))
#define NGAMECARS ((s32)(sizeof game_car / sizeof game_car[0]))

static void steer_input(Car *st, const PlayerRec *in)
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

static void pedal_input(Car *st, const PlayerRec *in)
{
    f32 q;
    s32 pad = in->port;
    if (race_over.unk_0_0 != 0) {
        st->gas = 0.0f;
        st->brake_728 = 0.0f;
        return;
    }
    if (in->gas == 19 || in->gas == 25) {
        st->gas = pad_sticks[NAT_IDX(pad, 4)].y;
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
        st->brake_728 = -pad_sticks[NAT_IDX(pad, 4)].y;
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

void car_controls(void)
{
    s32 i;
    for (i = 0; i < num_humans; i++) {
        PlayerRec *in = &players[NAT_IDX(i, 4)];
        Car *st;
        if (walk_disable != 0 || (gstate & 8)) {
            continue;
        }
        st = &cars[NAT_IDX(in->raw_0, NCARS)];
        pedal_input(st, in);
        steer_input(st, in);
        manual_gear_update(st, in);
        if (game_mode != 2 && race_over.unk_0_0 == 0 && (pad_buttons_cur(in->port) & in->btn731)) {
            st->flagB = 1;
        } else {
            st->flagB = 0;
        }
        if (game_mode != 6 && race_over.unk_0_0 == 0 && (edge_801403C0[NAT_IDX(in->port, 4)] & in->btn732)) {
            st->flagA = 1;
            continue;
        } else {
            st->flagA = 0;
        }
    }
}

PPRet pp_thunk_car_controls(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_controls();
    return r;
}
const PPPortInfo pp_info_car_controls = { "car_controls", 0x800E681Cu, "", 'v', 32, pp_thunk_car_controls, 'g' };

static void manual_gear_update(Car *st, const PlayerRec *in)
{
    s32 speed;
    s32 pad = in->port;
    if (st->enabled != 0) {
        return;
    }
    if (game_car[NAT_IDX(st->slot_7C6, NGAMECARS)].pl_excluded > 0 || race_over.unk_0_0 != 0) {
        return;
    }
    if (pad_buttons_cur(pad) & in->reverse) {
        st->gear_730 = -1;
        return;
    }
    if (edge_801403C0[NAT_IDX(pad, 4)] & in->geardn) {
        st->gear_730 = (s8)(st->gear_730 - 1);
        if (st->gear_730 <= 0) {
            st->gear_730 = 1;
        }
        return;
    }
    if (edge_801403C0[NAT_IDX(pad, 4)] & in->gearup) {
        st->gear_730 = (s8)(st->gear_730 + 1);
        if (st->gear_730 >= 5) {
            st->gear_730 = 4;
        }
        if (st->gear_730 != 0) {
            return;
        }
    } else if (st->gear_730 >= 0) {
        return;
    }
    speed = game_car[NAT_IDX(st->slot_7C6, NGAMECARS)].mph_F8_ >> 2;
    if (speed >= 111) {
        st->gear_730 = 4;
    } else if (speed >= 81) {
        st->gear_730 = 3;
    } else if (speed >= 51) {
        st->gear_730 = 2;
    } else {
        st->gear_730 = 1;
    }
}
