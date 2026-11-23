/*
 * nat_bridge.h -- the race and car state the Mac bridge (gcb.c) reports to the app, read from the native records.
 *
 * The bridge is plain C that cannot include native/types.h (its names clash with the system headers), so the typed reads and writes of the game's
 * records live here, in game/native/nat_bridge.c: cars[] (Car), game_car[] (CarData, the per-player race record), players[], slots[], checkpoints[], cp_hdr,
 * route_pts. Values are plain C types.
 */
#ifndef NAT_BRIDGE_H
#define NAT_BRIDGE_H
#include <stdint.h>
#include <stddef.h>

typedef struct NatBridgeCar {
    float pos[3];
    float vel[3];
    float M[9];             /* orientation, row major */
    float speed;            /* |vel| */
    int rpm;
    int gear;               /* -1 reverse, 1..4 */
    float steer, gas, brake;
    int lap;                /* laps completed */
    int next_cp;            /* next checkpoint */
    int kind;               /* 2: human */
    int place;              /* 0: first (race record of the car's player slot; 0 when the car has no slot) */
    int finished;
    float finish_time;
    float race_dist;
} NatBridgeCar;

/* the address word of the OSTask inside a scheduler task record (the frame the renderer reads through the model's address view) */
uint32_t nat_bridge_sched_task_address(const void *sched_task);
int nat_bridge_num_cars(void);                          /* cars in the race, 0..8 */
int nat_bridge_player_car(void);                        /* car index of the first local player */
void nat_bridge_car(int i, NatBridgeCar *o);
/* teleport / orient a car (pos feet, M row major), zero velocities */
void nat_bridge_place_car(int i, const float pos[3], const float M[9]);
float nat_bridge_race_time(void);
int nat_bridge_laps_to_win(void);
void nat_bridge_set_laps_to_win(int n);
int nat_bridge_num_checkpoints(void);
void nat_bridge_checkpoint(int i, float p[3]);
int nat_bridge_car_body(int slot);                      /* the car model of a player slot */
int nat_bridge_track_id(void);
uint32_t nat_bridge_game_state(void);
uint32_t nat_bridge_race_panel(void);                   /* the walk-disable word the race panel code reads */
int nat_bridge_road_points(void);                       /* number of road points, 0 when there is no road */
int nat_bridge_road_point(int i, int *x, int *z);       /* the x and z of road point i */


/* the car record around the car update the bridge guards: a fault inside the update restores the car and its player's race record */
#define NAT_BRIDGE_CAR_STATE_MAX 4096                  /* upper bound of nat_bridge_car_state_size() (checked in nat_bridge.c) */
size_t nat_bridge_car_state_size(void);
void nat_bridge_car_state_save(int i, void *dst);
void nat_bridge_car_state_restore(int i, const void *src);
int nat_bridge_car_kind(int i);                         /* 2: human */

/* the frame sync state the frame events of the display thread and the game thread's frame sync keep (frame_event_dispatch, frame_submit_and_poll_inputs) */
int nat_bridge_fs_render(void);                         /* the render flag (gGameStateFlag) */
void nat_bridge_fs_render_set(int v);
int nat_bridge_fs_pending(void);                        /* the game thread is past the frame sync */
int nat_bridge_fs_current(void);                        /* a frame was begun and not yet taken */
void nat_bridge_fs_current_set(int v);
void nat_bridge_frame_index_toggle(void);
uint32_t nat_bridge_rsp_depth(void);                    /* frames the RSP queue holds */
void nat_bridge_rsp_depth_add(int d);
void nat_bridge_done_toggle(void);                      /* the gfx task done message's toggle */
void nat_bridge_retraces_clear(void);                   /* fields since the last frame begin */
void nat_bridge_retraces_inc(void);
uint32_t nat_bridge_sc_fields(void);                    /* the scheduler's retrace count */
void nat_bridge_sc_fields_inc(void);
uint32_t nat_bridge_end_field(void);                    /* the retrace count the last frame end copied */
uint32_t nat_bridge_game_frames(void);                  /* game_loop passes */
void nat_bridge_go_flip(void);                          /* the race clock reached 0: GO (state 0x200000 -> 0x400000) */

/* the main menu and the CHEATS screen the standalone start and the options of the app drive */
int nat_bridge_cheat_code(int k, int *n, uint32_t held[20], uint32_t pressed[20]);   /* code record k: step count and the held / pressed controller bits of each step (game button bits); 0 when k is not a record */
void nat_bridge_menu_row_enable(int row);                                            /* the main menu's row enable table */
int nat_bridge_menu_selected(void);                                                  /* the main menu's selected row */

/* "Unlock all" (Rush2049-Mac/Sources/GameCoreBridge/gcb_unlock_all.h): the CHEATS screen's ALL CARS / ALL TRACKS / ALL PARTS switches and the game's unlock recompute */
int nat_bridge_unlock_switches_apply(void);                                          /* the three switches to 1; 1 when any of them was not 1 */
int nat_bridge_unlock_players_ready(void);                                           /* every local player has a profile chain the recompute can read */
void nat_bridge_unlock_recompute(void);                                              /* unl_recompute: the unlock tables of every local player */

#endif
