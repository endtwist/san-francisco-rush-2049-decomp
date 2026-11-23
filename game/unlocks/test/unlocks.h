/*
 * unlocks — declarations and RDRAM layout of the unlock system and cheats.
 *
 * Addresses of the per-player unlock arrays (tracks 19, cars 13, circuits 4, transmissions 8, engines 9, tires 5, frames 6), their
 * before-race snapshots, the profile record fields the rules read, the cheat state (21 cheats, code table of 22 records of 0xA4
 * bytes at 0x803B3460) and the cheats screen state, plus the game button bits and the prototypes of the unl_* functions.
 * The unl_call seam is how the decompiled code reaches callees of other subsystems (sound, UI, screen state).
 *
 * ROM: none (C helper)
 */
#ifndef GAMECORE_UNLOCKS_H
#define GAMECORE_UNLOCKS_H

#include "../../core/core.h"

/* ---- RAM layout (all byte-exact from the ROM code) ----------------------- */
#define UNL_NPLAYERS      0x8014A108u  /* s16 active player count (1..4)        */
#define UNL_SLOT_BASE     0x8014A118u  /* player slot, stride 0x4C               */
#define UNL_SLOT_STRIDE   0x4Cu
#define UNL_SLOT_HANDLE   0x48u        /* slot+0x48 -> X; *X -> Y; Y+0x2C -> Z;
                                          Z==0: no profile; *Z = profile record  */
/* per-player "unlocked" byte arrays (union of what the profile earned) */
#define UNL_TRACKS        0x80150DD8u  /* u8[p][19]: 0-5 TRACK1-6, 6-13 DM1-8,
                                          14-17 STUNT1-4, 18 OBSTACLE           */
#define UNL_CARS          0x80150E30u  /* u8[p][13]: CAR1..CAR13                 */
#define UNL_CIRCUITS      0x80150E88u  /* u8[p][4]: BEGINNER..EXTREME            */
#define UNL_TRANS         0x80150EB8u  /* u8[p][8]: transmissions                */
#define UNL_ENGINES       0x80150ED8u  /* u8[p][9]: engines                      */
#define UNL_TIRES         0x80150F00u  /* u8[p][5]: tires                        */
#define UNL_FRAMES        0x80150F40u  /* u8[p][6]: frames                       */
#define UNL_CIRC_SESSION  0x80150F7Cu  /* s8[4]: circuit placed this session     */
#define UNL_EXPANSION     0x80156994u  /* s8: memory expansion pak present       */
/* snapshot ("before the race") copies made by 0x800F5F90 */
#define UNL_OLD_TRACKS    0x801426A0u
#define UNL_OLD_CARS      0x801426F0u
#define UNL_OLD_CIRCUITS  0x80142750u
#define UNL_OLD_TRANS     0x80142780u
#define UNL_OLD_ENGINES   0x80142AD8u
#define UNL_OLD_TIRES     0x80142D78u
#define UNL_OLD_FRAMES    0x80142DC0u
#define UNL_NEW_FLAG      0x80142694u  /* s8[p]: something new was unlocked     */
#define UNL_NEW_AUX       0x80143F18u  /* s8[p]: cleared by the diff loop        */

/* profile record (the 0x810-byte player note body, 0x8013A028 + p*0x810) */
#define UNL_PR_RACE_MILES   0x0E4u     /* s32 x12, stride 0x60 (sum/10 = miles) */
#define UNL_PR_RACE_COINS   0x0E8u     /* u16 x6, stride 0x60: lo/hi coin bytes  */
#define UNL_PR_STUNT_COINS  0x548u     /* u16 x4, stride 0x40                    */
#define UNL_PR_STUNT_POINTS 0x518u     /* s32 x4, stride 0x40                    */
#define UNL_PR_BATTLE_POINTS 0x614u    /* u16 x8, stride 0x0C                    */
#define UNL_PR_CIRCUIT0     0x68Au     /* u16 x3 (circuit 0 placings)            */
#define UNL_PR_CIRCUIT1     0x6A6u     /* u16 x3                                 */
#define UNL_PR_CIRCUIT2     0x6C2u     /* u16 x3                                 */

/* cheats */
#define UNL_CHEAT_COUNT     21
#define UNL_CHEAT_REVEALED  0x8011648Cu /* s8[21]: code entered (item visible)  */
#define UNL_CHEAT_MENU_ON   0x801164A1u /* s8: CHEATS shown on the main menu     */
#define UNL_CHEAT_VALUE     0x801164A4u /* s16[21]: menu value mirror            */
#define UNL_CHEAT_ALLCARS   0x801164C0u /* = UNL_CHEAT_VALUE[14]                 */
#define UNL_CHEAT_ALLTRACKS 0x801164C2u /* = [15]                                */
#define UNL_CHEAT_ALLPARTS  0x801164C4u /* = [16]                                */
#define UNL_CODE_TABLE      0x803B3460u /* ovl1: 22 code records x 0xA4          */
#define UNL_CODE_STRIDE     0xA4u       /* u8 len; u32 hold[20] @+4; press[20] @+0x54 */
#define UNL_CODE_MAINMENU   0x803B41D4u /* record 21: the CHEATS-menu code       */
#define UNL_CODE_CUR        0x803B4278u /* u32 current record (0 = none)         */
#define UNL_CODE_DEADLINE   0x803B427Cu /* f32 seconds                           */
#define UNL_CODE_IDX        0x803B4280u /* u32 step index                        */
#define UNL_TIMER_SEC       0x8002EB90u /* f32 game clock (seconds)              */
#define UNL_IN_EDGE         0x8015694Cu /* u32 game-bit edges (all ports)        */
#define UNL_IN_HELD         0x80156944u /* u32 game-bit held  (all ports)        */
#define UNL_IN_UPDN         0x80149784u /* u32 up/down (auto-repeat) word        */
/* cheats screen state (ovl1) */
#define UNL_CS_INIT         0x803B308Cu /* s8 */
#define UNL_CS_HANDLE       0x803B3090u /* u32 UI handle from 0x800B37E8         */
#define UNL_CS_SEL          0x803B3094u /* s32 highlighted cheat 0..20           */
#define UNL_CS_EXIT         0x803B3098u /* s32 nonzero: leave to state 0x10      */
#define UNL_ABORT_FLAG      0x80157244u /* s8: leave to state 4                  */

/* game button bits (remap table 0x8011FAD4) */
enum {
    UNL_B_START = 0x1, UNL_B_A = 0x2, UNL_B_B = 0x4, UNL_B_Z = 0x80,
    UNL_B_L = 0x100, UNL_B_R = 0x200, UNL_B_DU = 0x400, UNL_B_DD = 0x800,
    UNL_B_DL = 0x1000, UNL_B_DR = 0x2000, UNL_B_CU = 0x4000, UNL_B_CD = 0x8000,
    UNL_B_CL = 0x10000, UNL_B_CR = 0x20000
};

/* ---- callee seam ----------------------------------------------------------
 * Functions the decompiled code calls that belong to other subsystems
 * (sound, UI element lists, screen-state machine). Production: NULL ->
 * loud stub (prints once, returns 0). The ROM oracle installs a recorder
 * so ROM and C call sequences can be compared. */
typedef u32 (*UnlCallFn)(u32 fn, u32 a0, u32 a1, u32 a2, u32 a3);
extern UnlCallFn unl_call;

/* ---- decompiled functions --------------------------------------------------*/
s32  unl_bitcount(u32 value, u32 nbits);              /* 0x800B78A4 */
s32  unl_memcmp(u32 a, u32 b, u32 n);                 /* 0x800A1910 */
void unl_recompute(void);                             /* 0x800F2A28 */
s32  pp_unl_any_circuit(s32 item);                       /* 0x800F7564 */
s32  unl_frame_unlocked(s32 player, s32 item);        /* 0x800F75B0 */
s32  unl_tire_unlocked(s32 player, s32 item);         /* 0x800F75D0 */
s32  unl_trans_unlocked(s32 player, s32 item);        /* 0x800F75EC */
s32  unl_engine_unlocked(s32 player, s32 item);       /* 0x800F7604 */
s32  unl_car_unlocked(s32 player, s32 item);          /* 0x800F7620 */
s32  pp_unl_any_track(s32 item);                         /* 0x800F7644 */
s32  unl_diff_new(void);                              /* 0x800F6234..0x800F63F0 (part of 0x800F5F90) */
void unl_snapshot(void);                              /* 0x800F6040..0x800F60E4 (part of 0x800F5F90) */
void unl_circuit_progress(void);                      /* 0x8039B120 (ovl1) */
void unl_name_cheat(u32 handle_y);                    /* 0x800CCFC8..0x800CD01C (part of 0x800CCEFC) */
s32  unl_cheat_code_step(void);                       /* 0x8038F648 (ovl1) */
void unl_cheats_screen(void);                         /* 0x8039C910 (ovl1) */
void unl_main_menu_code_tail(void);                   /* 0x803909C0..0x803909DC (part of 0x80390418) */

/* ---- helpers (not ROM functions) ------------------------------------------ */
/* profile record address of player p, or 0 if the slot has no profile */
u32  unl_profile(s32 p);

#endif
