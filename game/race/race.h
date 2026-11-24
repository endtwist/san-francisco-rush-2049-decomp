/*
 * race.h — race logic (checkpoints, laps, placing, finish).
 *
 * The functions work on the native records (Car, CarData, Checkpoint) of native/types.h.
 *
 * Per simulation tick the sim step calls the per-car update (which takes the race_car_snapshot), the race frame update and
 * race_check_checkpoints. A car that crosses its next checkpoint goes through race_passed_checkpoint (split time, lap time record, finish place,
 * sounds and the laps-to-go banner); race_distance_update ranks the cars by road distance and race_rank_update turns that into places.
 */
#ifndef GAMECORE_RACE_H
#define GAMECORE_RACE_H

#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Optional overrides for the callees owned by other subsystems; the race code calls them directly and the hooks are not consulted. */
typedef struct RaceHooks {
    /* snd_play sfx/announcer (id, slot, a2, a3) */
    void (*sfx_play)(s32 id, s32 slot, s32 a2, s32 a3);
    /* event_post HUD message (laps-to-go banner) */
    void (*hud_message)(s32 a0, f32 a1, s32 a2, s32 a3, s32 s10, s32 s14, s32 s18);
    /* time_to_digits: time -> text formatter used by the split display */
    void (*format_time)(f32 t, u32 dst_addr, s32 mode);
    /* race_distance_update */
    void (*distance_update)(void);
    /* race_branch_remap: branch-node remap used when a car is on a road branch */
    void (*branch_remap)(s32 branch, s32 node, s32* out_branch, s32* out_node);
    /* viGetTimeToDeadline / viAddTicks: music volume get/set (finish fade) */
    f32  (*music_get)(void);
    void (*music_set)(f32 v);
} RaceHooks;

extern RaceHooks race_hooks;

void race_check_checkpoints(void);
/* race_passed_checkpoint(Car *car, f32 t): native, typed (race.c); declared by the files that include native/types.h */
void race_rank_update(void);
void race_finish_place(s32 slot, f32 t);
void race_lap_time_record(s32 slot, f32 t);
void race_split_time(s32 slot, f32 t);

/* the race distance of every car: nearest road node search, checkpoint segment lengths, along-road length and projection */
void race_distance_update(void);
f32  race_road_length(s32 from, s32 to);
void race_road_next(s32 branch, s32 idx, s32* out_branch, s32* out_idx);
s32  race_car_tracked(s32 slot);
f32  race_vec_normalize(f32 v[3]);

/* race_car_snapshot: per-car state snapshot, called from the per-car update after the physics. It copies the car's velocity, its scaled velocity
 * and its position into the snapshot members; car_reckon_snapshot later copies the position on and the race record gets its position from there.
 * Not race logic itself. */
void race_car_snapshot(s32 car_index, s32 unused);

/* race_record_init: pp_race_record_init(Car *car, CarData *rec) is native and typed (race.c); it sets up a car's race record at race start. */

/* the race clock: while the race is running, ticks = ++ticks and race_clock = (f32)ticks * tick_len. The sim step runs twice per video frame, so
 * the tick counter advances by 2 per frame. race_sim_step does the same; this fragment is kept for the replay test. */
void race_clock_tick(void);

/* the whole per-tick sim step (game/race/sim_step.c): clock, speed magnitudes, car controls, local players (timebase, auto clutch, reset
 * request, car update), AI round-robin schedule, players_race_update, snd_listeners_update. */
void race_sim_step(void);

/* the vector magnitude sqrt(x*x+y*y+z*z), added in the order x*x + y*y, then + z*z */
f32 race_vec_mag(const f32 v[3]);

s32  race_branch_remap(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed);              /* native: branch.c */
s32  race_branch_map(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed, s32 depth);    /* native: branch.c */
s32  race_replay_step(s32 player, f32 *dt_out);  /* the mode-2 replay reader */
void race_route_progress(void);                 /* mode 5 */
void race_car_reset(s32 action, s32 index);
/* race_respawn_place(Car *car): native, typed (respawn.c) */
void race_frame_players(void);
void race_frame_update(void);                   /* the per-frame race update */
void race_player_update(void);                  /* per-viewport camera and contacts */
void race_init(void);                           /* race and car init */
void race_stunt_frame(void);                    /* mode 4 */
void race_drone_catchup(void);                  /* drone speed by place */
void race_state_update(void);                   /* the race state machine (the GO flip) */

#ifdef __cplusplus
}
#endif
#endif /* GAMECORE_RACE_H */
