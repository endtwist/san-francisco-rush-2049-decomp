/* ============================================================================
 * SELECT MODE screen (game state 0x40) — ovl1 front-end module.
 *
 * Module state (ovl1 .bss, 0x803B42F4..0x803B46A4):
 *   0x803B42F4 + i*0x40  per-item 3D pill records (7 items):
 *                          +0x04 s32 anim handle (-1 = none)
 *                          +0x08 f32 highlight timer
 *   0x803B4634  s32 screen-active flag (cleared on exit)
 *   0x803B4678  s8  screen set up (0 -> run setup 0x803998C0)
 *   0x803B4679  s8  item-activity rows [progress_idx*7 + item]
 *   0x803B467C  u32 screen object handle (released on exit)
 *   0x803B469C  s32 selection (0..6)
 *   0x803B46A0  s32 confirm (1 = A, 2 = B/back)
 * Globals:
 *   0x8015694C  u32 controller edge word (A/B = 3/4, UP = 0x400, DOWN = 0x800)
 *   0x8014A108  s16 progress index / player count (row select)
 *   0x8014A110  s32 selected game mode (written on confirm)
 *   0x80157244  s8  abort-to-state-4 flag
 *
 * NOTE: this supersedes the earlier Rush2049-Mac/Sources/RushFrontend/fe_menu.c
 * port, which misread the input words (it treated 0x801174BC/B4 as button
 * words; they are the game-state latch/current state, and UP/DOWN come from
 * the controller edge word 0x8015694C bits 0x400/0x800).
 * ==========================================================================*/
#include "fe_native.h"

#define MODE_ITEMS      0x803B42F4u
#define MODE_ACTIVE     0x803B4634u
#define MODE_SETUP      0x803B4678u
#define MODE_ROWS       0x803B4679u
#define MODE_SCREENOBJ  0x803B467Cu
#define MODE_SEL        0x803B469Cu
#define MODE_CONFIRM    0x803B46A0u
#define CTL_EDGE        0x8015694Cu
#define PROGRESS_IDX    0x8014A108u
#define GAME_MODE       0x8014A110u

/* menu_item_active — 0x80399394 (ovl1, 88 B). T1 hand port.
 * Item 5 (OBSTACLE) additionally requires progress_unlocked(0x12).
 * Validation: differential vs ROM code, all 7 items x progress rows
 * (test/fe_diff.c "mode_item_active"). */
s32 fe_mode_item_active_80399394(s32 item)
{
    u32 sp = fe_frame_push(0x18);
    s16 idx = fe_rs16(PROGRESS_IDX);
    s32 v = fe_rs8(MODE_ROWS + (u32)(idx * 7) + (u32)item);
    if (item == 5) {
        if (fe_inv1(0x800F7644u, 0x12) == 0) v = 0;
    }
    (void)sp;
    fe_frame_pop(0x18);
    return v;
}

static s32 item_active(s32 i) { return (s32)fe_inv1(0x80399394u, (u32)i); }

/* shared exit path (three copies in the ROM, identical effect):
 * stop the 7 item animations, clear the screen, release resources. */
static void mode_screen_exit(void)
{
    for (u32 rec = MODE_ITEMS; rec != MODE_ACTIVE; rec += 0x40) {
        s32 h = fe_rs32(rec + 4);
        if (h != -1) {
            fe_inv1(0x80090254u, (u32)(s32)(s16)h);   /* anim_stop((s16)h) */
            fe_w32(rec + 4, (u32)-1);
        }
    }
    fe_w32(MODE_ACTIVE, 0);
    u32 obj = fe_r32(MODE_SCREENOBJ);
    if (obj != 0) {
        fe_inv1(0x800B358Cu, obj);                    /* obj_release */
        fe_w32(MODE_SCREENOBJ, 0);
    }
    fe_inv0(0x800B557Cu);                             /* fe_free_screen_res */
    fe_w8(MODE_SETUP, 0);
}

/* mode-select state handler — 0x80399D10 (ovl1, 1340 B). T1 hand port.
 * Validation: differential vs ROM code on the SELECT MODE RDRAM dump with
 * input/state perturbations (test/fe_diff.c "mode_input_*"). */
void fe_mode_select_input_80399D10(void)
{
    u32 sp = fe_frame_push(0xB0);
    u32 latch = fe_r32(0x801174BCu);

    if (latch != 1) {
        if (fe_r32(0x801174B4u) == latch) {
            fe_w32(0x801174BCu, 1);                   /* entered: latch */
        } else {
            /* arrived from a foreign state: bounce */
            fe_inv1(0x800B5570u, latch == 0x4000 ? 0x4000u : 0x80u);
            fe_frame_pop(0xB0);
            return;
        }
    }

    if (fe_rs8(MODE_SETUP) == 0)
        fe_inv0(0x803998C0u);                         /* screen setup */

    /* keep the selection on an active item */
    if (!item_active(fe_rs32(MODE_SEL))) {
        s32 a;
        do {
            a = fe_rs32(MODE_SEL) + 1;
            fe_w32(MODE_SEL, (u32)a);
            if (a >= 7) { fe_w32(MODE_SEL, 0); a = 0; }
        } while (!item_active(a));
    }

    fe_inv0(0x803993ECu);                             /* 3D pill animation */

    u32 ctl = fe_r32(CTL_EDGE);
    if (ctl & 3) {
        fe_inv1(0x800B5FC4u, ctl);                    /* sfx_confirm */
        fe_w32(MODE_CONFIRM, 1);
    } else if (ctl & 4) {
        fe_inv1(0x800B5FC4u, ctl);
        fe_w32(MODE_CONFIRM, 2);
    } else if (ctl & 0x400) {                         /* UP */
        fe_inv1(0x800B5F4Cu, ctl);                    /* sfx_nav */
        s32 a;
        do {
            a = fe_rs32(MODE_SEL) - 1;
            fe_w32(MODE_SEL, (u32)a);
            if (a < 0) { a = 6; fe_w32(MODE_SEL, 6); }
        } while (!item_active(a));
    } else if (ctl & 0x800) {                         /* DOWN */
        fe_inv1(0x800B5F4Cu, ctl);
        s32 a;
        do {
            a = fe_rs32(MODE_SEL) + 1;
            fe_w32(MODE_SEL, (u32)a);
            if (a >= 7) { fe_w32(MODE_SEL, 0); a = 0; }
        } while (!item_active(a));
    }

    /* a player whose controller vanished -> back to the players screen */
    {
        u32 v1 = 0x8014A118u;
        for (s32 i = 0; i < fe_rs16(PROGRESS_IDX); i++, v1 += 0x4C) {
            u32 p = fe_r32(fe_r32(fe_r32(v1 + 0x48)) + 8);
            if (p != 0) {
                u32 port = fe_r8(fe_r32(p) + 0x10);
                fe_w32(sp + 0x70, v1);                 /* ROM spills v1 here */
                if (fe_inv1(0x800A361Cu, port) != 0) {
                    mode_screen_exit();
                    fe_inv1(0x800B5570u, 0x20);
                    fe_frame_pop(0xB0);
                    return;
                }
            }
        }
    }

    if (fe_rs8(0x80157244u) != 0) {
        mode_screen_exit();
        fe_inv1(0x800B5570u, 0x4);
        fe_frame_pop(0xB0);
        return;
    }

    if (fe_r32(MODE_CONFIRM) != 0) {
        mode_screen_exit();
        s32 conf = fe_rs32(MODE_CONFIRM);
        if (conf == 1) {
            u32 sel = fe_r32(MODE_SEL);
            if (sel < 7) {
                /* jump table @ 0x803B9560: mode = sel; CIRCUIT (3) has its
                 * own select screen (state 0x4000), the rest go to SELECT
                 * TRACK (state 0x80) */
                fe_w32(GAME_MODE, sel);
                fe_inv1(0x800B5570u, sel == 3 ? 0x4000u : 0x80u);
            }
        } else if (conf == 2) {
            fe_inv1(0x800B5570u, 0x20);               /* back: players */
        }
        fe_w32(MODE_CONFIRM, 0);
    }
    fe_frame_pop(0xB0);
}
