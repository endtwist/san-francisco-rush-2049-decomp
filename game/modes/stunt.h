/*
 * stunt — declarations for stunt-mode trick scoring.
 *
 * All state lives in the RDRAM mirror at the ROM's addresses (core.h accessors). The
 * per-player stunt record is at 0x80152038 + player * 0x78 (active flag, no-bonus
 * flag, best stunt, current points, last score, total, sequence count, last trick
 * type, per-type counts for the current, previous and cumulative combos, wing
 * measure and its message, bonus message, multiplier, new-type count and the landed
 * flag; offsets are the SR_* constants). The per-player trick detector slice is at
 * 0x801569B8 + player * 0x7C. Trick types: 0 back flip, 1 front flip, 2 left roll,
 * 3 right roll, 4 spin, 5 twist, 6 two-wheel, 7 wheelie, 8 endo, 9 air time, 11 land.
 * Types 10 and 12 or more make the ROM read an uninitialised stack word as the
 * points; no caller passes them, and g_stunt_stale_points stands in for that word.
 *
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 * ROM: 0x800C2004 (520 bytes)  stunt_detect_wheelie
 * ROM: 0x800C220C (524 bytes)  stunt_detect_endo
 */
#ifndef GAMECORE_MODES_STUNT_H
#define GAMECORE_MODES_STUNT_H
#include "../core/core.h"

/* Per-player stunt record: 0x80152038 + player*0x78 (stride from
 * `sll t6,t1,4; subu; sll 3` in 0x800C1B60). Field names are ours; offsets
 * and widths are from the instructions that touch them. */
#define STUNT_REC_BASE   0x80152038u
#define STUNT_REC_STRIDE 0x78u
#define STUNT_REC_ADDR(p) (STUNT_REC_BASE + (u32)(p) * STUNT_REC_STRIDE)
enum {
    SR_ACTIVE      = 0x00, /* s16  set to 1 on every award                        */
    SR_NO_BONUS    = 0x02, /* s16  !=0: landing skips bonus/score commit          */
    SR_LAST_TIME   = 0x04, /* f32  game clock (0x801543CC) at last award          */
    SR_BEST        = 0x08, /* s32  best single stunt  (HUD "BEST STUNT")          */
    SR_CUR         = 0x0C, /* s32  points of the stunt in progress                */
    SR_LAST_SCORE  = 0x10, /* s32  final points of the last landed stunt          */
    SR_TOTAL       = 0x14, /* s32  total stunt points (HUD score box)             */
    SR_SEQ         = 0x18, /* s32  number of type changes in this stunt           */
    SR_LAST_TYPE   = 0x1C, /* s32  last trick type awarded                        */
    SR_CNT         = 0x20, /* s16[10] per-type award count, this stunt            */
    SR_PREV        = 0x34, /* s16[10] per-type counts of the last landed stunt    */
    SR_CUM         = 0x48, /* s16[10] per-type cumulative counts                  */
    SR_WING        = 0x60, /* f32  wing measure (==0 -> NO WINGS, <=3 -> PARTIAL) */
    SR_WING_MSG    = 0x64, /* u8   1=NO WINGS X7, 2=PARTIAL WINGS X2              */
    SR_WING_MSG_PREV = 0x65,
    SR_MSG         = 0x66, /* u8   bonus id (3..10 combo, 11..13 perfect)         */
    SR_MSG_PREV    = 0x67,
    SR_MULT        = 0x68, /* s32  multiplier (starts 1)                          */
    SR_MULT_SHOWN  = 0x6C, /* s32  copy of SR_MULT after each award               */
    SR_NEW_TYPES   = 0x70, /* s32  count of new trick types after the first       */
    SR_LANDED      = 0x74, /* s32  1 after a type-11 (landing) award              */
};
/* Per-player trick-detector state, cleared on landing: 0x801569B8 + p*0x7C. */
#define STUNT_DET_BASE   0x801569B8u
#define STUNT_DET_STRIDE 0x7Cu
#define STUNT_CLOCK_ADDR 0x801543CCu  /* f32 game clock read by the award fn */

/* Trick types (string index = 264 + type in the 0x8019D934 table; verified by
 * the point/bonus tables and the WHEELIE detector 0x800C2004). */
enum {
    STUNT_BACK_FLIP = 0, STUNT_FRONT_FLIP = 1, STUNT_LEFT_ROLL = 2,
    STUNT_RIGHT_ROLL = 3, STUNT_SPIN = 4, STUNT_TWIST = 5, STUNT_2WHEEL = 6,
    STUNT_WHEELIE = 7, STUNT_ENDO = 8, STUNT_AIR_TIME = 9,
    STUNT_LAND = 11       /* commit: apply bonuses, add to total */
};
#define STUNT_STR_TRICK0  264  /* "BACK FLIP" */
#define STUNT_STR_MSG_BIAS 271 /* bonus id 3 -> 274 "TRIPLE BONUS X10" */

/* Globals read by the detectors (names unknown; addresses exact). */
#define STUNT_G_MODE_ADDR  0x80157238u  /* s32: >=3 ends wheelie/endo; ==2 enables forced start */
#define STUNT_G_F728_ADDR  0x8015F728u  /* s32 */
#define STUNT_G_F730_ADDR  0x8015F730u  /* s32 */
/* Car struct (0x808 bytes) wheel measures used by the detectors. */
#define STUNT_CAR_BASE   0x8014A250u
#define STUNT_CAR_STRIDE 0x808u
/* detector flags word (DET+0): bit 2 = ENDO active, bit 4 = WHEELIE active;
 * ENDO times at DET+0x44/0x48, WHEELIE times at DET+0x4C/0x50. */

/* 0x800C2004 (520 B): WHEELIE detector, awards type 7 every 0.15 s after
 * the first 0.25 s. ROM convention: player in s1; clobbers f20/f22/f24. */
void stunt_detect_wheelie(s32 player);
/* 0x800C220C (524 B): ENDO detector (type 8), mirrored wheel pairs; its
 * start test has a different short-circuit shape than the wheelie one
 * (5F8>2.5 alone starts an endo), reproduced exactly. */
void stunt_detect_endo(s32 player);

/* 0x800C1B60 (1188 bytes). ROM calling convention is non-standard:
 * a0 = type, t1 = player (and s0 is clobbered). */
void stunt_award(s32 player, s32 type);

/* Types 10 and >=12 make the ROM read an uninitialised stack word
 * (0x18(sp)) as the points value; no ROM caller passes them (all 12 call
 * sites checked). The C port uses this variable in that case. */
extern s32 g_stunt_stale_points;
#endif
