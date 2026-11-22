/*
 * race_sim_step — the per-tick simulation step.
 *
 * Runs when the game state has the pre-GO, racing or attract bit set and the sim
 * run flag (running) is set. It advances the tick counter and the race clock, sets
 * each car's speed, reads the controls of every local player, steps each local
 * player's car (through the replay timing in game mode 2), steps the AI cars in a
 * round-robin schedule, and ends with the players' race update. The tick length
 * is the data word tick_len, not compiled in.
 *
 * ROM: 0x800E6AF8 (1336 bytes)
 * Native: the cars, their records and the local players are cars[], game_car[] and players[]; the AI schedule is ai_schedule (rows of three
 * halfwords) with the row and column words, the row after a wrap and the cursor in the car list (ai_list). The replay step's delta time is a word of the
 * original's frame (ghost_frame, not converted yet, writes it). The others are direct calls of the converted functions.
 *
 * dc-direct: 0x800E681C=input/car_controls.c, 0x800E5C9C=physics/car_auto_clutch.c, 0x800C3578=modes/stunt_abort.c, 0x800C54F0=cars/car_respawn_start.c,
 * 0x800E56F8=cars/update_model.c, 0x800D5050=race/players_race_update.c, 0x800DEC8C=frontend/snd_listeners_update.c
 */
#include <math.h>
#include "runtime/pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"

#undef car_controls
#undef car_auto_clutch
#undef car_respawn_start

void car_controls(void);
void car_auto_clutch(Car *car);
void car_respawn_start(s16 slot, s32 arg1);
void pp_stunt_abort(s32 idx);
void pp_update_model(s32 index);
void pp_players_race_update(void);
void pp_snd_listeners_update(void);

#define GSTATE_RUNNING_BITS 0x00600008u   /* pre-GO, racing, attract */
#define GSTATE_RACING 0x00400000u
#define GAME_MODE_REPLAY 2
#define GAME_MODE_BATTLE 6
#define GAME_MODE_STUNT 4
#define RESET_SPEED_LIMIT 10.0f           /* with the elimination rule a car resets only below this speed */

/* non-replay timebase: delta time from the tick difference, then catch up */
static void car_timebase(Car *car, f32 tick_length)
{
    s32 d = framecount - car->fastin_lasttime;

    car->fastin_modeltime = (f32)d * tick_length;
    car->fastin_lasttime = framecount;
    car->clock = race_clock;
}

void race_sim_step(void);

void race_sim_step(void)
{
    u32 *delta_cell;
    f32 tick_length;
    f32 delta_time;
    s32 ticks;
    s32 n;
    s32 i;
    s32 p;
    s16 col;
    s16 per_tick;
    s32 row;

    if (!(gstate & GSTATE_RUNNING_BITS))
        return;
    if (running == 0)
        return;

    delta_cell = NAT_FRAME_SLOT(0x10, 0);       /* the delta time ghost_frame writes: a word of the original's frame */

    /* clock */
    ticks = framecount + 1;
    framecount = ticks;
    tick_length = tick_len;
    race_clock = (f32)ticks * tick_length;

    /* speed magnitude */
    for (i = 0; i < 6; i++) {
        Car *car;
        f32 x;
        f32 y;
        f32 z;
        f32 xy;
        f32 zz;

        if (game_car[i].pl_input != NULL)
            continue;
        car = &cars[i];
        if (car->s7CA != 0)
            continue;
        x = car->reckon_RWA_x;
        y = car->reckon_RWA_y;
        z = car->reckon_RWA_z;
        xy = x * x + y * y;
        zz = z * z;
        car->magvel_3F0 = sqrtf(zz + xy);
    }

    car_controls();

    /* local players. n mirrors the ROM's stack word: written only in
     * mode 2, read by the "step again" test in every mode, kept across players
     * (its value on entry is stack garbage in the ROM; 0 here). */
    n = 0;
    for (p = 0; p < local_player_count; p++) {
        const PlayerRec *player = &NAT_AT(players, p);
        Car *car = &NAT_AT(cars, player->raw_0);
        s32 again = 0;

        for (;;) {
            s32 mode = game_mode;
            s32 ci;

            if (mode == GAME_MODE_REPLAY) {
                s32 f;

                n = ghost_frame(p, nat_map_n64(delta_cell));
                if (n < 0)
                    break;
                memcpy(&delta_time, delta_cell, sizeof delta_time);
                f = car->fastin_lasttime + 1;
                car->fastin_lasttime = f;
                car->fastin_modeltime = delta_time;
                car->clock = (f32)f * delta_time;
            } else {
                car_timebase(car, tick_length);
            }
            car_auto_clutch(car);

            if (car->flagA != 0) {
                mode = game_mode;
                if ((mode != GAME_MODE_BATTLE || car->enabled != 0)
                    && (gstate & GSTATE_RACING)
                    && car->respawn == -1) {
                    const CarData *rec = &NAT_AT(game_car, player->raw_0);

                    if (rec->place_locked_EF == 0 && rec->pl_excluded == 0 && race_over.unk_0_0 == 0) {
                        s32 go = 1;

                        if (elimination_rule != 0)
                            go = car->magvel_3F0 < RESET_SPEED_LIMIT && rec->clear == 0;
                        if (go) {
                            if (mode == GAME_MODE_STUNT)
                                pp_stunt_abort(p);
                            car->state_6CC = 1;
                            car_respawn_start(player->raw_0, 0);
                        }
                    }
                }
            }

            ci = player->raw_0;
            if (NAT_AT(game_car, ci).pl_excluded < 2)
                pp_update_model(ci);
            else
                rom_phys_phase_a_tail(nat_map_n64(car));

            if (game_mode == GAME_MODE_REPLAY && !again && n > 0) {
                again = 1;
                continue;
            }
            break;
        }
    }

    /* AI schedule */
    col = (s16)(ai_sched_col + 1);
    ai_sched_col = col;
    row = ai_sched_row;
    if (NAT_AT(ai_schedule, row * 3 + col) == -1) {
        ai_sched_col = 0;
        ai_sched_row = track_801527A4.sched_row;
        row = ai_sched_row;
    }
    per_tick = NAT_AT(ai_schedule, row * 3 + ai_sched_col);
    if (per_tick > 0) {
        s16 k;

        for (k = 0; k < per_tick; k = (s16)(k + 1)) {
            Car *car = &NAT_AT(cars, NAT_AT(ai_list, track_801527A4.ai_cursor).car_index_0);

            car_timebase(car, tick_length);
            pp_update_model(car->slot_7C6);
            track_801527A4.ai_cursor = (s16)(track_801527A4.ai_cursor + 1);
            if (!(track_801527A4.ai_cursor < ai_count))
                track_801527A4.ai_cursor = 0;
        }
    }
    if (track_801527A4.ai_cursor == 0)
        pp_players_race_update();
    pp_snd_listeners_update();
}
