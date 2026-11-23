/*
 * car_controls — per-frame car control update from the players' bindings.
 *
 * For each of the num_humans player records with a car (cars + 2056 * car), unless the walker is disabled
 * (walk_disable) or game state bit 8 is set, it runs car_pedal_input, car_steer_input and car_manual_gear_update, then sets the
 * car's byte +0x731 (map slot 9 held, off in race kind 2 or when frozen) and +0x732 (map slot 6 pressed this frame, off in race
 * kind 6 or when frozen). car_manual_gear_update is the gear step: reverse button forces gear -1, the gear
 * down/up buttons (map slots 4, 3) step within 1..4, and leaving reverse or gear 0 picks a gear from the car's speed
 * (thresholds 0x33, 0x51, 0x6F of speed / 4). car_steer_input and car_pedal_input are the ports in car_steer_input.c and
 * car_pedal_input.c, called directly.
 *
 * ROM: 0x800E681C (716 bytes)  car_controls
 * ROM: 0x800E6AE8 (8 bytes)  car_manual_gear_update (called from car_controls)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "input/pad_homes.h"

void car_steer_input(Car *st, const PlayerRec *in);   /* input/car_steer_input.c */
void car_pedal_input(Car *st, const PlayerRec *in);   /* input/car_pedal_input.c */
void car_controls(void);
static void manual_gear_update(Car *st, const PlayerRec *in);

#define NCARS ((s32)(sizeof cars / sizeof cars[0]))
#define NGAMECARS ((s32)(sizeof game_car / sizeof game_car[0]))

void car_controls(void)
{
    s32 i;
    for (i = 0; i < num_humans; i++) {
        PlayerRec *in = &players[NAT_IDX(i, 4)];
        Car *st;
        if (walk_disable != 0 || (gstate & 8)) {
            continue;
        }
        st = &cars[NAT_IDX(in->car_slot, NCARS)];
        car_pedal_input(st, in);
        car_steer_input(st, in);
        manual_gear_update(st, in);
        if (game_mode != 2 && race_over.flag == 0 && (pad_buttons_cur(in->port) & in->btn731)) {
            st->flagB = 1;
        } else {
            st->flagB = 0;
        }
        if (game_mode != 6 && race_over.flag == 0 && (pad_edge_now[NAT_IDX(in->port, 4)] & in->btn732)) {
            st->flagA = 1;
            continue;
        } else {
            st->flagA = 0;
        }
    }
}

static void manual_gear_update(Car *st, const PlayerRec *in)
{
    s32 speed;
    s32 pad = in->port;
    if (st->enabled != 0) {
        return;
    }
    if (game_car[NAT_IDX(st->slot, NGAMECARS)].pl_excluded > 0 || race_over.flag != 0) {
        return;
    }
    if (pad_buttons_cur(pad) & in->reverse) {
        st->mainin_gear = -1;
        return;
    }
    if (pad_edge_now[NAT_IDX(pad, 4)] & in->geardn) {
        st->mainin_gear = (s8)(st->mainin_gear - 1);
        if (st->mainin_gear <= 0) {
            st->mainin_gear = 1;
        }
        return;
    }
    if (pad_edge_now[NAT_IDX(pad, 4)] & in->gearup) {
        st->mainin_gear = (s8)(st->mainin_gear + 1);
        if (st->mainin_gear >= 5) {
            st->mainin_gear = 4;
        }
        if (st->mainin_gear != 0) {
            return;
        }
    } else if (st->mainin_gear >= 0) {
        return;
    }
    speed = game_car[NAT_IDX(st->slot, NGAMECARS)].mph_F8_ >> 2;
    if (speed >= 111) {
        st->mainin_gear = 4;
    } else if (speed >= 81) {
        st->mainin_gear = 3;
    } else if (speed >= 51) {
        st->mainin_gear = 2;
    } else {
        st->mainin_gear = 1;
    }
}
