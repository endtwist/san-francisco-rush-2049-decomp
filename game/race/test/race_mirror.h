/*
 * race_mirror.h -- the address and offset constants the tests of the race code use to read and write the car, record and checkpoint
 * memory of a recorded image (test_race.c, oracle_race.c). The race code itself uses the typed records.
 */
#ifndef RACE_MIRROR_H
#define RACE_MIRROR_H
#include "../race.h"

/* ---- addresses (all verified against trace_race1 / the race memory dump, references/race-rules.md) - */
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
#define RACE_G_NUM_CARS      0x80152744u  /* s8 cars in race */
#define RACE_G_TOTAL_LAPS    0x80152734u  /* s16 laps to win */
#define RACE_G_LAP_LENGTH    0x801543ACu  /* f32 sum of checkpoint segment lengths */
#define RACE_G_CLOCK         0x8002EB90u  /* f32 game clock (s) */
#define RACE_G_DEBUG_FLAGS   0x801174B4u  /* u32; bit 3 suppresses lap counting */
#define RACE_G_SFX_ENABLE    0x8010FFC0u  /* s8 */
#define RACE_G_LAPS_LEFT     0x80152014u  /* s8 min laps-to-go shown to the player */
#define RACE_G_LEAD_TIME     0x80152018u  /* f32 clock when "1st place" was called */
#define RACE_G_LEAD_FLAG     0x80152031u  /* s8 */
#define RACE_G_MUSIC_DONE    0x80152718u  /* s8 */
#define RACE_G_FINISHED      0x80110680u  /* s8[slot] */
#define RACE_G_FINISH_CLOCK  0x80110668u  /* f32[slot] clock at finish */
#define RACE_G_SPLIT_SHOW    0x80142740u  /* f32[slot] split display timer */
#define RACE_G_SPLIT_TIME    0x80142770u  /* f32[slot] last split */
#define RACE_G_SPLIT_LAST    0x80142AC8u  /* f32[slot] time at previous split */
#define RACE_G_LAP_INDEX     0x80144018u  /* u8[slot] laps recorded */
#define RACE_G_LAP_TIMES     0x80149A78u  /* f32[slot][8] lap times */
#define RACE_G_BEST_LAP      0x80144DA8u  /* f32[slot] best lap */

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
#define REC_PL_ACTIVE     0x308  /* s8 */
#define REC_COLLIDABLE     0x309  /* s8 */
#define REC_COLLIDE_TIME     0x30C  /* f32 */
#define REC_COLLIDE_COUNT     0x311  /* u8 flags */
#define REC_CLEAR     0x358  /* s8 */
#define REC_OUT      0x359  /* s8 >0: car out of the running order */

static inline u32 race_car(int i)  { return RACE_CAR_BASE + (u32)i * RACE_CAR_STRIDE; }
static inline u32 race_rec(int s)  { return RACE_REC_BASE + (u32)s * RACE_REC_STRIDE; }


/* race record fields of the road search (rec = RACE_REC_BASE + slot*0x3B8) */
#define REC_BRANCH   0x0FA  /* s16 road branch the car is on, -1 = main road */
#define REC_NODE     0x0FC  /* s16 nearest node (on REC_BRANCH) */
#define REC_MAINNODE 0x0FE  /* s16 last accepted main-road node */
#define CAR_POS      0x22C  /* f32[3] */
#define CAR_ENABLED     0x640  /* s8 */
#define CAR_HIDE_CAR     0x7DF  /* s8 */


#define RACE_G_RUNNING       0x801525F0u  /* u16 race running */
#define RACE_G_TICKS         0x80143FF4u  /* s32 race ticks */
#define RACE_G_TICK_LEN      0x8002AFB8u  /* f32 1/60 */
#define RACE_G_RACE_CLOCK    0x801543CCu  /* f32 race time; copied to car+0x714 -> REC_TIME */
#define RACE_G_RR_COUNTER    0x801161D0u  /* s32 round-robin 0..3 for AI records */


#endif
