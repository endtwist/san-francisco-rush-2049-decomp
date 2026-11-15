/* ============================================================================
 * gamecore/debugmenu — MAIN MENU hidden entries (WEB SITE / CHEATS / DEBUG /
 * PATH EDITOR / EXIT GAME), the main-menu cheat-code detector, and the hidden
 * build stamp on the MIDWAY legal screen. Doc: docs/055-debug-menu-path-editor.md
 *
 * All functions are decompiled from the ROM (ovl1 = raw deflate @ ROM
 * 0xB5C534, loaded at 0x8038A400; main segment) and validated by
 * test/dm_diff.c against the ROM's own machine code (mipsi oracle) on
 * emulator RDRAM dumps, plus an emulator-trace replay (see STATUS.md).
 *
 * Calls to functions outside this subsystem go through dm_call_hook (below),
 * keyed by ROM address. The default hook is a loud stub (GC_STUB), so a host
 * that has not wired a callee sees it printed once.
 * ==========================================================================*/
#ifndef GAMECORE_DEBUGMENU_H
#define GAMECORE_DEBUGMENU_H

#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- RDRAM addresses (all verified in docs/055) ------------------------- */
#define DM_GSTATE        0x801174B4u /* u32 current game state (one bit) */
#define DM_GSTATE_NEXT   0x801174B8u /* u32 next game state */
#define DM_GSTATE_LATCH  0x801174BCu /* u32 state-entry latch */
#define DM_ANY_CUR       0x80156944u /* u32 OR of ports' held game buttons */
#define DM_ANY_EDGE      0x8015694Cu /* u32 OR of ports' new presses */
#define DM_P1_CUR        0x80156978u /* u32 port-0 held game buttons */
#define DM_NPLAYERS      0x8014A108u /* s16 selected player count */
#define DM_PADS          0x80156CF0u /* PadState[4] stride 0x10, +0 s8 connected */
#define DM_CHEATS_UNLOCK 0x801164A1u /* s8 main-menu CHEATS item unlocked */
#define DM_TIME_NOW      0x8002EB90u /* f32 seconds clock (cheat timeout) */
#define DM_ITEM_TABLE    0x803B65E4u /* s8[10] ovl1 static: item enabled (ROM: 1 1 1 1 1 0 0 0 0 0) */
#define DM_MENU_REC      0x803B6610u /* item records [10], stride 0x3C, +4 = object handle */
#define DM_MENU_REC_END  0x803B6A48u /* also: s32 "records live" flag */
#define DM_MENU_SEL      0x803B6A68u /* s32 selected item 0..9 */
#define DM_PAD_COUNT     0x803B6A6Cu /* s32 connected controllers (leading run) */
#define DM_MENU_ACTION   0x803B6A70u /* s32 0 none / 1 activate / 2 back */
#define DM_MENU_READY    0x803B65DCu /* s8 setup done */
#define DM_MENU_OBJ      0x803B65E0u /* u32 extra UI object (freed on exit) */
#define DM_CHEAT_SEQ     0x803B4278u /* u32 -> active button sequence */
#define DM_CHEAT_DEADL   0x803B427Cu /* f32 deadline for the next step */
#define DM_CHEAT_STEP    0x803B4280u /* s32 steps matched so far */
#define DM_CHEAT_SEQS    0x803B3460u /* sequence table, stride 0xA4 (22 entries) */
#define DM_CHEAT_MAINSEQ 0x803B41D4u /* entry 21: the main-menu CHEATS unlock */
#define DM_UI_CTX4       0x8017A4E4u /* u32 -> UI string block (ctx+4) */
#define DM_BUILD_DATE    0x8002E440u /* char* "07-17-00" (ROM 0x2F060) */
#define DM_BUILD_TIME    0x8002E444u /* char* "02:26:18" */
#define DM_BUILT_FMT     0x803B87E8u /* "Built %s %s" */

/* main-menu items (string table index 167 + i) */
enum { DM_ITEM_PLAYERS, DM_ITEM_RECORDS, DM_ITEM_OPTIONS, DM_ITEM_AUDIO, DM_ITEM_VIDEO,
       DM_ITEM_WEBSITE, DM_ITEM_CHEATS, DM_ITEM_DEBUG, DM_ITEM_PATHEDITOR, DM_ITEM_EXIT,
       DM_ITEM_COUNT };

/* game buttons (input.h layout, remapped by RDRAM 0x8011FAD4) */
#define DM_B_START 0x00001u
#define DM_B_A     0x00002u
#define DM_B_B     0x00004u
#define DM_B_Z     0x00080u
#define DM_B_L     0x00100u
#define DM_B_R     0x00200u
#define DM_B_DU    0x00400u
#define DM_B_DD    0x00800u
#define DM_B_DL    0x01000u
#define DM_B_DR    0x02000u
#define DM_B_CU    0x04000u
#define DM_B_CD    0x08000u
#define DM_B_CL    0x10000u
#define DM_B_CR    0x20000u

/* ---- external-call hook -------------------------------------------------
 * addr = ROM function; a[0..3] = $a0..$a3, then o32 stack args (sp+0x10..);
 * f[] = $f12, $f14 single-precision args. Returns $v0. */
typedef u32 (*DmCallHook)(u32 addr, const u32* a, int na, const f32* f, int nf);
extern DmCallHook dm_call_hook;
u32 dm_call_default(u32 addr, const u32* a, int na, const f32* f, int nf);

/* ---- decompiled functions ---------------------------------------------- */
/* 0x8038F744 main_menu_item_active (ovl1, 88 B) */
s32  dm_main_item_active(s32 item);
/* 0x800B5570 set_next_game_state (main, 12 B) */
void dm_set_next_state(u32 state);
/* 0x8038F648 cheat_seq_step (ovl1, 236 B): returns 1 when the active button
 * sequence completes this frame. */
s32  dm_cheat_seq_step(void);
/* 0x8038FF90 cheat_seq_select (ovl1, 64 B): activate sequence `idx`. */
void dm_cheat_seq_select(s32 idx);
/* 0x80390418 main_menu_handler (ovl1, 1552 B): game state 0x10, once per frame.
 * Item activation: PLAYERS->0x20 RECORDS->0x2000 OPTIONS->0x200 AUDIO->0x800
 * VIDEO->0x1000 WEB SITE->(nothing) CHEATS->0x08000000 DEBUG->0x10000000
 * (no handler exists: dead state) PATH EDITOR->(nothing) EXIT GAME->sound
 * commands 1,7 + empty stub 0x800EE7AC. */
void dm_main_menu_handler(void);
/* 0x800C87F4 / 0x800C878C: post sound-thread command 1 / 7 (main, 104 B each) */
void dm_snd_cmd1(void);
void dm_snd_cmd7(void);
/* 0x803A6A28 midway_screen_draw (ovl1, 296 B): legal screen text; draws
 * "Built 07-17-00 02:26:18" iff port-0 holds exactly C-U+C-D+C-L+C-R. */
s32  dm_midway_screen_draw(u32 elem);

/* ---- helpers for hosts / docs (not ROM functions) ----------------------- */
/* the 10 values dm_main_item_active() returns right now */
void dm_item_mask(s32 out[DM_ITEM_COUNT]);
/* decode cheat sequence `idx` (0..21): n steps of {held, edge} masks */
int  dm_cheat_seq_decode(s32 idx, u32 held[20], u32 edge[20]);

#ifdef __cplusplus
}
#endif
#endif
