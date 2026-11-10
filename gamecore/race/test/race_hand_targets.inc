/* race_hand_targets.inc — docs/066 hand ports under oracle_hand.c.
 * Each run_* wrapper takes the o32 integer args of the case line (pointer
 * args are N64 addresses into the mirror) and returns v0. */
s32 race_branch_remap(s32 node, s32 pos, u32 out_node, u32 out_pos, s32 stop_typed);
s32 race_branch_map(s32 node, s32 pos, u32 out_node, u32 out_pos, s32 stop_typed, s32 depth);

static u32 run_branch_remap(const u32 *a) { return (u32)race_branch_remap((s32)a[0], (s32)a[1], a[2], a[3], (s32)a[4]); }
static u32 run_branch_map(const u32 *a) { return (u32)race_branch_map((s32)a[0], (s32)a[1], a[2], a[3], (s32)a[4], (s32)a[5]); }

s32 race_replay_step(s32 player, u32 dt_out);
static u32 run_replay_step(const u32 *a) { return (u32)race_replay_step((s32)a[0], a[1]); }

void race_route_progress(void);
static u32 run_route_progress(const u32 *a) { (void)a; race_route_progress(); return 0; }

void race_car_reset(s32 action, s32 index);
static u32 run_car_reset(const u32 *a) { race_car_reset((s32)a[0], (s32)a[1]); return 0; }

void race_respawn_place(u32 car);
static u32 run_respawn_place(const u32 *a) { race_respawn_place(a[0]); return 0; }

void race_frame_players(void);
void race_frame_update(void);
static u32 run_frame_players(const u32 *a) { (void)a; race_frame_players(); return 0; }
static u32 run_frame_update(const u32 *a) { (void)a; race_frame_update(); return 0; }

void race_player_update(void);
static u32 run_player_update(const u32 *a) { (void)a; race_player_update(); return 0; }

void race_init(void);
static u32 run_race_init(const u32 *a) { (void)a; race_init(); return 0; }

void race_stunt_frame(void);
static u32 run_stunt_frame(const u32 *a) { (void)a; race_stunt_frame(); return 0; }

void race_drone_catchup(void);
static u32 run_drone_catchup(const u32 *a) { (void)a; race_drone_catchup(); return 0; }

void race_state_update(void);
static u32 run_race_state(const u32 *a) { (void)a; race_state_update(); return 0; }

void race_countdown(void);
void race_go_reset(void);
f32 race_time_limit(void);
static u32 run_countdown(const u32 *a) { (void)a; race_countdown(); return 0; }
static u32 run_go_reset(const u32 *a) { (void)a; race_go_reset(); return 0; }
static u32 run_time_limit(const u32 *a) { (void)a; f32 f = race_time_limit(); u32 w; memcpy(&w, &f, 4); return w; }

/* race.c 0x800ECC18 (docs/043 / docs/066 sec. 13): the distance update with its
 * branch path (0x800D3430 call modelled at the ROM's frame) */
void race_distance_update(void);
static u32 run_distance_update(const u32 *a) { (void)a; race_distance_update(); return 0; }

/* race.c 0x800D1CE0 (o32: a0 = slot, a1 = the f32 finish time's bits) */
void race_finish_place(s32 slot, f32 t);
static u32 run_finish_place(const u32 *a) { f32 t; memcpy(&t, &a[1], 4); race_finish_place((s32)a[0], t); return 0; }

#define RACE_HAND_TARGETS \
    { "countdown", 0x800FBF2Cu, 0x5Cu, run_countdown, NULL, 0 }, \
    { "go_reset", 0x800FBE60u, 0x78u, run_go_reset, NULL, 0 }, \
    { "time_limit", 0x800FBED8u, 0x54u, run_time_limit, NULL, 2 }, \
    { "race_state", 0x800FBF88u, 0xA70u, run_race_state, "800D6160=t0;800C9210=f20,f22,s1,s2", 0 }, \
    { "drone_catchup", 0x800F93A0u, 0x1614u, run_drone_catchup, "800F92C8=f12,f14,f16,f18,f20", 0 }, \
    { "stunt_frame", 0x800C2BE0u, 0x998u, run_stunt_frame, "800C1B60=t1,a0,a1;800C2944=t1;800C26C4=t1;800C2430=t1;800C220C=s1;800C2004=s1", 0 }, \
    { "race_init", 0x800EC2F8u, 0x61Cu, run_race_init, NULL, 0 }, \
    { "player_update", 0x800EB90Cu, 0x7D0u, run_player_update, NULL, 0 }, \
    { "frame_players", 0x800EC0DCu, 0xB4u, run_frame_players, NULL, 0 }, \
    { "frame_update", 0x800FA9B4u, 0x39Cu, run_frame_update, NULL, 0 }, \
    { "respawn_place", 0x800D3B28u, 0x125Cu, run_respawn_place, "800D348C=s0,s2,s3;800C46D0=a0,a1,a2,s0", 0 }, \
    { "car_reset", 0x800E543Cu, 0x2BCu, run_car_reset, NULL, 0 }, \
    { "route_progress", 0x800D169Cu, 0x22Cu, run_route_progress, NULL, 0 }, \
    { "replay_step", 0x800E5D64u, 0x510u, run_replay_step, NULL, 1 }, \
    { "branch_remap", 0x800D3430u, 0x5Cu, run_branch_remap, NULL, 1 }, \
    { "branch_map", 0x800D2FA8u, 0x488u, run_branch_map, NULL, 1 }, \
    { "distance_update", 0x800ECC18u, 0xA54u, run_distance_update, NULL, 0 }, \
    { "finish_place", 0x800D1CE0u, 0x374u, run_finish_place, NULL, 0 },
