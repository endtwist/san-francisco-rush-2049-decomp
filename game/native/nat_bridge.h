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

/* the RSP's address word of the OSTask inside a scheduler task record (the display-list boundary, nat_gbi.h gfx_address_of): what the renderer is handed */
struct OSScTask;
uint32_t nat_bridge_rsp_task_word(const struct OSScTask *task);
/* The frame's output buffers as the RSP reads them: the bytes [phys, phys + n) (physical addresses, n a multiple of 4, phys word aligned) that
 * fall in a frame block (frame_dl, at taskrec[i].commands) or a vertex buffer (vtx_buffer) are written to dst as the big-endian words of the
 * typed records; the other bytes of dst are left as they are. */
void nat_bridge_frame_bytes(uint32_t phys, uint8_t *dst, uint32_t n);
/* the original's bytes of physical [phys, phys + n) composed from the typed state (game/native/nat_records.c; nat_gbi.h): the renderer's page source */
void gfx_page_read(uint32_t phys, uint8_t *dst, uint32_t n);
/* Other typed output blocks a display list reads (the SELECT TRACK venue models' display lists and vertex blocks, game/frontend/fe10_tracksetup.c):
 * the block at n64 (size bytes) holds, from byte rec_off on, display-list commands (GfxCmd) or vertices (VtxRec) in the host's order;
 * nat_bridge_frame_bytes writes them as the big-endian words the RSP reads. An entry lives until nat_bridge_out_remove(host). */
enum { NAT_BRIDGE_OUT_CMDS = 1, NAT_BRIDGE_OUT_VTX = 2 };
void nat_bridge_out_add(uint32_t n64, const void *host, uint32_t size, uint32_t rec_off, int kind);
void nat_bridge_out_remove(const void *host);
int nat_bridge_num_cars(void);                          /* cars in the race, 0..8 */
int nat_bridge_player_car(void);                        /* car index of the first local player */
void nat_bridge_car(int i, NatBridgeCar *o);
/* the wreck chain of a car and its race record (the crash-test tools: crash byte, wreck state, respawn event, respawn counter, selector, clock) */
typedef struct NatBridgeWreck {
    int crash;              /* the car's crash byte */
    int wreck;              /* the race record's wreck state */
    int respawn_event;      /* the race record's respawn event */
    int respawn;            /* the car's respawn counter */
    int selected;
    float clock;
} NatBridgeWreck;
void nat_bridge_wreck(int i, NatBridgeWreck *o);
/* teleport / orient a car (pos feet, M row major), zero velocities */
void nat_bridge_place_car(int i, const float pos[3], const float M[9]);
/* the road resource of the venue: its header counts, a replacement block (tables re-pointed as the loader road_tables_init does; the block is copied
 * and kept) and the cars' ground caches (grid leaf words, last wheel polygons, surface polygon) cleared */
int nat_bridge_road_header(uint16_t counts[6]);         /* 0 when there is no road */
int nat_bridge_road_swap(const uint8_t *road, size_t len);   /* 0 = swapped; -1 = block too small for its header */
void nat_bridge_road_clear_caches(void);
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

uint32_t nat_bridge_game_frames(void);                  /* game_loop passes */

/* the main menu and the CHEATS screen the standalone start and the options of the app drive */
int nat_bridge_cheat_code(int k, int *n, uint32_t held[20], uint32_t pressed[20]);   /* code record k: step count and the held / pressed controller bits of each step (game button bits); 0 when k is not a record */
void nat_bridge_menu_row_enable(int row);                                            /* the main menu's row enable table */
int nat_bridge_menu_selected(void);                                                  /* the main menu's selected row */

/* "Unlock all" (Rush2049-Mac/Sources/GameCoreBridge/gcb_unlock_all.h): the CHEATS screen's ALL CARS / ALL TRACKS / ALL PARTS switches and the game's unlock recompute */
int nat_bridge_unlock_switches_apply(void);                                          /* the three switches to 1; 1 when any of them was not 1 */
int nat_bridge_unlock_players_ready(void);                                           /* every local player's profile chain (reference, slot, data link, block) is there for the recompute */
void nat_bridge_unlock_recompute(void);                                              /* unl_recompute: the unlock tables of every local player */

#endif
