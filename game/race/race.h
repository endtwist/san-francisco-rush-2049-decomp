/* ============================================================================
 * game/race/race.h — race logic (checkpoints, laps, placing, finish)
 *
 * Decompiled from the resident main segment of San Francisco Rush 2049 (USA)
 * (code read from the race RDRAM dump; see references/race-rules.md). Every
 * function runs against the gamecore RDRAM mirror (core.h) at the game's own
 * N64 addresses, so the data layout is byte-exact by construction (the
 * fe_menu.c "RDRAM mirror" pattern,  B.1).
 *
 * Call graph found in the ROM (per simulation tick, sim thread 0x800E7808):
 *   0x800E6AF8 sim_step
 *     ├─ 0x800E56F8 per-car update (x cars)     -- physics/AI, NOT race logic
 *     │    ├─ 0x800D4D84 car_net_snapshot       -- copies vel/pos to car+0x734..
 *     │    └─ 0x800E05F0 car_sound_update       -- engine/tyre sound (not race)
 *     └─ ... 0x800FB2C8 -> 0x800FA9B4 -> 0x800F8EC8 race_check_checkpoints
 *              ├─ 0x800D24C8 race_passed_checkpoint
 *              │    ├─ 0x800D2458 race_split_time        (local player)
 *              │    ├─ 0x800D2054 race_lap_time_record   (human slots)
 *              │    ├─ 0x800D1CE0 race_finish_place
 *              │    │    └─ 0x800D1AB0 race_rank_update
 *              │    ├─ 0x80092360 sfx_play                (hook)
 *              │    └─ 0x800D197C hud_message             (hook)
 *              ├─ 0x800ECC18 race_distance_update
 *              │    └─ 0x800D3430 branch remap            (pp_call: branch.c race_branch_remap)
 *              └─ 0x800D1AB0 race_rank_update
 * ==========================================================================*/
#ifndef GAMECORE_RACE_H
#define GAMECORE_RACE_H

#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- addresses (all verified against trace_race1 / rdram_race2, references/race-rules.md) - */
#define RACE_CAR_BASE        0x8014A250u  /* car struct array (0x808 stride) */
#define RACE_CAR_STRIDE      0x808u
#define RACE_REC_BASE        0x80152818u  /* per-player race record (0x3B8 stride) */
#define RACE_REC_STRIDE      0x3B8u
#define RACE_CP_HDR          0x80151CE8u  /* checkpoint track header (s16 fields) */
#define RACE_CP_TABLE        0x80151CF4u  /* checkpoint entries (0x50 stride) */
#define RACE_CP_STRIDE       0x50u
#define RACE_PREV_POS        0x80152218u  /* f32[3] per player: pos at last check */
#define RACE_PREV_DOT        0x801527E8u  /* f32 per player: last plane distance */
#define RACE_SLOT_STATUS     0x80153E88u  /* 8-byte per-slot records, +7 = kind */

#define RACE_G_GAME_MODE     0x8014A110u  /* s32: 1 = no race logic, 2 = (multi) */
#define RACE_G_NUM_HUMANS    0x8014A108u  /* s16 */
#define RACE_G_LOCAL_SLOT    0x8014A118u  /* u8 local player's slot */
#define RACE_G_NUM_CARS      0x80152744u  /* s8 cars in race */
#define RACE_G_TOTAL_LAPS    0x80152734u  /* s16 laps to win */
#define RACE_G_NUM_PLAYERS   0x801543CAu  /* s16 race records in use */
#define RACE_G_LAP_LENGTH    0x801543ACu  /* f32 sum of checkpoint segment lengths */
#define RACE_G_CLOCK         0x8002EB90u  /* f32 game clock (s) */
#define RACE_G_TICK_DT       0x8002EB94u  /* f32 tick length (1/30 s) */
#define RACE_G_DEBUG_FLAGS   0x801174B4u  /* u32; bit 3 suppresses lap counting */
#define RACE_G_SFX_ENABLE    0x8010FFC0u  /* s8 */
#define RACE_G_LAPS_LEFT     0x80152014u  /* s8 min laps-to-go shown to the player */
#define RACE_G_FINAL_LAP     0x80152015u  /* s8 "final lap" flag */
#define RACE_G_LEAD_TIME     0x80152018u  /* f32 clock when "1st place" was called */
#define RACE_G_LEAD_FLAG     0x80152031u  /* s8 */
#define RACE_G_LEAD_ENABLE   0x80153FD2u  /* s16 */
#define RACE_G_MUSIC_DONE    0x80152718u  /* s8 */
#define RACE_G_FINISHED      0x80110680u  /* s8[slot] */
#define RACE_G_FINISH_CLOCK  0x80110668u  /* f32[slot] clock at finish */
#define RACE_G_SPLIT_SHOW    0x80142740u  /* f32[slot] split display timer */
#define RACE_G_SPLIT_TIME    0x80142770u  /* f32[slot] last split */
#define RACE_G_SPLIT_LAST    0x80142AC8u  /* f32[slot] time at previous split */
#define RACE_G_SPLIT_TEXT    0x80143AC8u  /* char[slot][8] formatted split */
#define RACE_G_LAP_INDEX     0x80144018u  /* u8[slot] laps recorded */
#define RACE_G_LAP_TIMES     0x80149A78u  /* f32[slot][8] lap times */
#define RACE_G_BEST_LAP      0x80144DA8u  /* f32[slot] best lap */
#define RACE_K_FINISH_BASE   0x80124178u  /* f32 rodata 5999.999 */

/* checkpoint header fields (s16 at RACE_CP_HDR + off) */
#define CPH_LOOP     0x02   /* index after wrap */
#define CPH_FINISH   0x04   /* finish-line checkpoint */
#define CPH_BEFORE   0x06   /* checkpoint that arms lap counting */
#define CPH_COUNT    0x08   /* number of checkpoints */
/* checkpoint entry fields */
#define CP_POS       0x00   /* f32[3] */
#define CP_NORMAL    0x0C   /* f32[3] plane normal */
#define CP_RADIUS2   0x18   /* s32 radius^2 (x/z plane) */
#define CP_NODE      0x22   /* s16 road node index (ROM: hdr + c*0x50 + 0x2E) */
#define CP_SEGLEN    0x4C   /* f32 length of segment to next checkpoint */

/* car struct fields (car = RACE_CAR_BASE + i*0x808) */
#define CAR_RESPAWN  0x6C4  /* s16, -1 = driving normally */
#define CAR_SLOT     0x7C6  /* s16 player slot (index into records) */
#define CAR_ACTIVE   0x7C8  /* s16 */
#define CAR_KIND     0x7CC  /* s8: 2 = human */
#define CAR_FLAGS    0x7D4  /* u32 */
#define CAR_LAPARMED 0x7DC  /* s8: lap counting armed */
#define CAR_LAST_CP  0x7E2  /* s16 last checkpoint passed */
#define CAR_NEXT_CP  0x7E4  /* s16 next checkpoint */
#define CAR_LAPS     0x7E8  /* s8 laps completed */
#define CAR_CP_SIDE  0x7E9  /* s8 side of next checkpoint plane (+1/-1) */
#define CAR_DONE_A   0x7EA  /* s8 */
#define CAR_DONE_B   0x7EB  /* s8 */
/* race record fields (rec = RACE_REC_BASE + slot*0x3B8) */
#define REC_TIME     0x004  /* f32 race time (s) */
#define REC_POS      0x008  /* f32[3] position copy */
#define REC_PLACE    0x0EE  /* s8 place, 0 = first */
#define REC_LOCKED   0x0EF  /* s8 1 = finished/place locked, -1 = excluded */
#define REC_FINTIME  0x0F0  /* f32 race time at finish */
#define REC_DIST     0x100  /* f32 race distance (ranking key) */
#define REC_ODO      0x108  /* f32 odometer */
#define REC_F308     0x308  /* s8 */
#define REC_F309     0x309  /* s8 */
#define REC_F30C     0x30C  /* f32 */
#define REC_F311     0x311  /* u8 flags */
#define REC_F358     0x358  /* s8 */
#define REC_OUT      0x359  /* s8 >0: car out of the running order */

static inline u32 race_car(int i)  { return RACE_CAR_BASE + (u32)i * RACE_CAR_STRIDE; }
static inline u32 race_rec(int s)  { return RACE_REC_BASE + (u32)s * RACE_REC_STRIDE; }
static inline u32 race_cp(int c)   { return RACE_CP_TABLE + (u32)c * RACE_CP_STRIDE; }

/* ---- hooks for callees owned by other subsystems ------------------------
 * Every hook defaults to a loud stub (GC_STUB, prints once). */
typedef struct RaceHooks {
    /* 0x80092360 sfx/announcer (id, slot, a2, a3) — audio subsystem */
    void (*sfx_play)(s32 id, s32 slot, s32 a2, s32 a3);
    /* 0x800D197C HUD message (laps-to-go banner) — hud subsystem */
    void (*hud_message)(s32 a0, f32 a1, s32 a2, s32 a3, s32 s10, s32 s14, s32 s18);
    /* 0x800D2128 time -> text formatter used by the split display — hud */
    void (*format_time)(f32 t, u32 dst_addr, s32 mode);
    /* 0x800ECC18 race distance update. Default (NULL) = the decompiled
     * race_distance_update(); tests may override it. */
    void (*distance_update)(void);
    /* 0x800D3430 branch-node remap used when a car is on a road branch.
     * Default (NULL) = the ROM call itself through pp_call (branch.c
     * race_branch_remap in production; ROM code under the oracle), with the
     * out words in 0x800ECC18's frame. Tests may override. */
    void (*branch_remap)(s32 branch, s32 node, s32* out_branch, s32* out_node);
    /* 0x80001578 / 0x8000153C music volume get/set (finish fade) — audio.
     * Default (NULL) = pp_call to the ROM addresses. */
    f32  (*music_get)(void);
    void (*music_set)(f32 v);
} RaceHooks;

extern RaceHooks race_hooks;     /* zero-initialised: sfx/hud/format_time loud stubs, distance/branch/music the ROM calls */

/* ---- decompiled functions ---------------------------------------------- */
void race_check_checkpoints(void);                  /* 0x800F8EC8 */
void race_passed_checkpoint(u32 car, f32 t);        /* 0x800D24C8 */
void race_rank_update(void);                        /* 0x800D1AB0 */
void race_finish_place(s32 slot, f32 t);            /* 0x800D1CE0 */
void race_lap_time_record(s32 slot, f32 t);         /* 0x800D2054 */
void race_split_time(s32 slot, f32 t);              /* 0x800D2458 */

/* race distance (REC_DIST) for every car: nearest road node search +
 * checkpoint segment lengths + along-road length + projection. */
void race_distance_update(void);                    /* 0x800ECC18 */
f32  race_road_length(s32 from, s32 to);            /* 0x800BA00C */
void race_road_next(s32 branch, s32 idx, s32* out_branch, s32* out_idx); /* 0x800B9F60 */
s32  race_car_tracked(s32 slot);                    /* 0x800CF604 */
f32  race_vec_normalize(f32 v[3]);                  /* 0x80098A54 */

/* road graph (Track data; header at RACE_ROAD) */
#define RACE_ROAD            0x801407F0u  /* u16 count, ptr nodes(s16 xyz), u8 nbranch, ptr branches */
#define RACE_K_NEAR2         0x80124574u  /* f32 10000.0 */
#define RACE_K_BRANCH2       0x80124578u  /* f32 2500.0 */
#define RACE_K_HUGE          0x8012457Cu  /* f32 1e20 */
#define RACE_K_FAR2          0x80124580u  /* f32 40000.0 */
#define RACE_K_LOST2         0x80124584u  /* f32 40000.0 */
#define RACE_G_LAP1_LENGTH   0x80152800u  /* f32 first-lap distance */
#define REC_BRANCH   0x0FA  /* s16 road branch the car is on, -1 = main road */
#define REC_NODE     0x0FC  /* s16 nearest node (on REC_BRANCH) */
#define REC_MAINNODE 0x0FE  /* s16 last accepted main-road node */
#define CAR_POS      0x22C  /* f32[3] */
#define CAR_F640     0x640  /* s8 */
#define CAR_F7DF     0x7DF  /* s8 */

/* 0x800D4D84 (120 B): per-car state snapshot, called from the per-car update
 * 0x800E56F8 after physics: car+0x734 = car+0x214 (3 f32), car+0x740 =
 * car+0x220 * car+0x7F4 (velocity scaled), car+0x74C = car+0x22C (pos).
 * 0x800D4DFC later copies car+0x74C -> car+0x794, which 0x800E847C copies
 * to REC_POS: this is how the race record gets its position. NOT race logic
 * itself (references/ai-drivers.md guessed it was). */
void race_car_snapshot(s32 car_index, s32 unused);  /* 0x800D4D84 */

/* 0x800EC270: per-car race-record checkpoint init at race start (a0 = car,
 * a1 = record). Called from the race/car init 0x800EC2F8 (not decompiled). */
void race_record_init(u32 car, u32 rec);           /* 0x800EC270 */

/* Race clock: fragment of sim_step 0x800E6AF8 (0x800E6B40..0x800E6B9C):
 * while RACE_G_RUNNING != 0, ticks = ++RACE_G_TICKS; RACE_G_RACE_CLOCK =
 * (f32)ticks * RACE_G_TICK_LEN. The trace shows ticks advancing by 2 per
 * frame: the sim step itself runs twice per video frame (references/car-physics.md; the
 * former note "second increment site 0x800E5D64" was wrong — 0x800E5D64 is
 * the mode-2 replay reader and never touches the tick counter). Superseded
 * by race_sim_step(), kept for the replay test. */
void race_clock_tick(void);

/* 0x800E6AF8 the whole per-tick sim step (game/race/sim_step.c,
 * references/car-physics.md): clock, speed magnitudes, car controls, local players (timebase,
 * auto clutch, reset request, car update), AI round-robin schedule,
 * players_race_update, 0x800DEC8C. Runs on the mirror; callees via pp_call. */
void race_sim_step(void);
#define RACE_G_RUNNING       0x801525F0u  /* u16 race running */
#define RACE_G_TICKS         0x80143FF4u  /* s32 race ticks */
#define RACE_G_TICK_LEN      0x8002AFB8u  /* f32 1/60 */
#define RACE_G_RACE_CLOCK    0x801543CCu  /* f32 race time; copied to car+0x714 -> REC_TIME */
#define RACE_G_RR_COUNTER    0x801161D0u  /* s32 round-robin 0..3 for AI records */

/* 0x8008B3C8 vec3 magnitude (sqrt(x*x+y*y+z*z) in the ROM's add order) */
f32 race_vec_mag(const f32 v[3]);

/* references/race-rules.md hand ports (mirror-based, callees via pp_call; each validated by
 * game/race/test/oracle_hand.c and registered in game/race/race_adapters.c) */
s32  race_branch_remap(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed);              /* 0x800D3430 (native: branch.c) */
s32  race_branch_map(s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 stop_typed, s32 depth);    /* 0x800D2FA8 (native: branch.c) */
s32  race_replay_step(s32 player, u32 dt_out);  /* 0x800E5D64 mode-2 replay reader */
void race_route_progress(void);                 /* 0x800D169C mode 5 */
void race_car_reset(s32 action, s32 index);     /* 0x800E543C */
void race_respawn_place(u32 car);               /* 0x800D3B28 */
void race_frame_players(void);                  /* 0x800EC0DC */
void race_frame_update(void);                   /* 0x800FA9B4 per-frame race update */
void race_player_update(void);                  /* 0x800EB90C per-viewport camera / contacts */
void race_init(void);                           /* 0x800EC2F8 race/car init */
void race_stunt_frame(void);                    /* 0x800C2BE0 mode 4 */
void race_drone_catchup(void);                  /* 0x800F93A0 drone speed by place */
void race_state_update(void);                   /* 0x800FBF88 race state machine (GO flip) */

#ifdef __cplusplus
}
#endif
#endif /* GAMECORE_RACE_H */
