/*
 * debugmenu — the main menu handler and the hidden developer entries.
 *
 * dm_main_menu_handler is the front-end main-menu state (game state 0x10), run once per frame: it limits the player count to the
 * leading run of connected controllers, reads START / A / B / left / right / up / down, skips inactive items with
 * dm_main_item_active, animates, and on activation tears the item objects down and sets the next game state (PLAYERS 0x20, RECORDS
 * 0x2000, OPTIONS 0x200, AUDIO 0x800, VIDEO 0x1000, CHEATS 0x08000000, DEBUG 0x10000000, which has no handler; WEB SITE and PATH EDITOR
 * do nothing; EXIT GAME posts two sound commands and calls an empty function). dm_main_item_active reads the item-enabled table:
 * only the first five items are enabled in the shipped table, CHEATS follows its unlock byte and DEBUG also needs L held.
 * dm_cheat_seq_step is the button-code matcher that unlocks CHEATS. dm_snd_cmd1 and dm_snd_cmd7 post sound-thread commands 1
 * (stop music) and 7 (stop all voices). dm_midway_screen_draw draws the legal screen text, plus "Built <date> <time>" while port 0
 * holds exactly C-up, C-down, C-left and C-right, and a line when the expansion pak is present. Calls into other subsystems go
 * through dm_call_hook, keyed by ROM address.
 *
 * ROM: 0x80390418 (1552 bytes)  dm_main_menu_handler
 * ROM: 0x8038F744 (88 bytes)  dm_main_item_active
 * ROM: 0x8038F648 (236 bytes)  dm_cheat_seq_step
 * ROM: 0x800B5570 (12 bytes)  dm_set_next_state
 * ROM: 0x800C87F4 (104 bytes)  dm_snd_cmd1
 * ROM: 0x800C878C (104 bytes)  dm_snd_cmd7
 * ROM: 0x803A6A28 (296 bytes)  dm_midway_screen_draw
 */
#include "debugmenu.h"
#include <stdio.h>

/* ---- external calls ----------------------------------------------------- */
u32 dm_call_default(u32 addr, const u32* a, int na, const f32* f, int nf)
{
    (void)a; (void)na; (void)f; (void)nf;
    /* One line per distinct callee: these are front-end services owned by
     * other subsystems (sound, UI objects, screen setup). */
    static u32 seen[64]; static int nseen;
    for (int i = 0; i < nseen; i++) if (seen[i] == addr) return 0;
    if (nseen < 64) seen[nseen++] = addr;
    fprintf(stderr, "STUB: debugmenu external call 0x%08X not wired (returns 0)\n", addr);
    return 0;
}
DmCallHook dm_call_hook = dm_call_default;

static u32 call0(u32 fn) { return dm_call_hook(fn, 0, 0, 0, 0); }
static u32 call1(u32 fn, u32 a0) { u32 a[1] = { a0 }; return dm_call_hook(fn, a, 1, 0, 0); }
static u32 call2(u32 fn, u32 a0, u32 a1) { u32 a[2] = { a0, a1 }; return dm_call_hook(fn, a, 2, 0, 0); }
static u32 call3(u32 fn, u32 a0, u32 a1, u32 a2) { u32 a[3] = { a0, a1, a2 }; return dm_call_hook(fn, a, 3, 0, 0); }
static u32 callf1(u32 fn, f32 f12) { f32 f[1] = { f12 }; return dm_call_hook(fn, 0, 0, f, 1); }
static u32 callf2(u32 fn, f32 f12, f32 f14) { f32 f[2] = { f12, f14 }; return dm_call_hook(fn, 0, 0, f, 2); }

/* ---- 0x8038F744 main_menu_item_active ------------------------------------
 * lb table[item]; item 7 (DEBUG) additionally needs L held (DM_ANY_CUR bit
 * 0x100); item 6 (CHEATS) reads the unlock byte instead of the table.
 * In the ROM table only items 0-4 are 1, and nothing in main or ovl1 writes
 * the table (no code reference exists), so WEB SITE / DEBUG / PATH EDITOR /
 * EXIT GAME can never be selected in the shipped game. */
s32 dm_main_item_active(s32 item)
{
    u32 p = DM_ITEM_TABLE + (u32)item;
    s32 v = gc_rs8(p);
    if (item == 7 && !(gc_r32(DM_ANY_CUR) & 0x100)) v = 0;
    if (p == DM_ITEM_TABLE + 6) v = gc_rs8(DM_CHEATS_UNLOCK);
    return (s8)v;
}

/* ---- 0x800B5570 set_next_game_state --------------------------------------- */
void dm_set_next_state(u32 state) { gc_w32(DM_GSTATE_NEXT, state); }

/* ---- 0x8038F648 cheat_seq_step -------------------------------------------
 * Sequence record (stride 0xA4): u8 n @+0; u32 held[20] @+4; u32 edge[20] @+0x54.
 * Step i matches when every held[i] bit is held, every edge[i] bit was newly
 * pressed, and no other button is pressed or held. Any foreign press resets
 * the sequence; each step must come within 1.0 s (DM_TIME_NOW) of the last. */
s32 dm_cheat_seq_step(void)
{
    u32 seq = gc_r32(DM_CHEAT_SEQ);
    if (seq == 0) return 0;
    s32 step = gc_rs32(DM_CHEAT_STEP);
    if (step != 0) {
        if (gc_rf32(DM_CHEAT_DEADL) <= gc_rf32(DM_TIME_NOW)) {   /* c.le.s */
            gc_w32(DM_CHEAT_STEP, 0);
            step = 0;
        }
    }
    u32 rec   = seq + (u32)step * 4u;
    u32 edgeM = gc_r32(rec + 0x54);
    u32 heldM = gc_r32(rec + 4);
    u32 edge  = gc_r32(DM_ANY_EDGE);
    u32 other = ~(edgeM | heldM);
    if (other & edge) { gc_w32(DM_CHEAT_STEP, 0); return 0; }
    u32 held = gc_r32(DM_ANY_CUR);
    if ((held & heldM) != heldM) return 0;
    if ((edge & edgeM) != edgeM) return 0;
    if (other & held) return 0;
    gc_wf32(DM_CHEAT_DEADL, gc_rf32(DM_TIME_NOW) + 1.0f);
    gc_w32(DM_CHEAT_STEP, (u32)(step + 1));
    if ((u32)(step + 1) != gc_r8(seq)) return 0;
    return 1;
}

/* selection walk shared by the three "skip inactive items" loops */
static void sel_next(void)
{
    s32 s;
    do {
        s = gc_rs32(DM_MENU_SEL) + 1;
        gc_w32(DM_MENU_SEL, (u32)s);
        if (s >= 10) { gc_w32(DM_MENU_SEL, 0); s = 0; }
    } while (!dm_main_item_active(s));
}
static void sel_prev(void)
{
    s32 s;
    do {
        s = gc_rs32(DM_MENU_SEL) - 1;
        gc_w32(DM_MENU_SEL, (u32)s);
        if (s < 0) { gc_w32(DM_MENU_SEL, 9); s = 9; }
    } while (!dm_main_item_active(s));
}

/* free the 10 item objects + the extra UI object (both exit paths) */
static void menu_teardown(void)
{
    u32 obj = gc_r32(DM_MENU_OBJ);
    if (obj) { call1(0x800B358Cu, obj); gc_w32(DM_MENU_OBJ, 0); }
    call0(0x800B557Cu);
    for (u32 rec = DM_MENU_REC; rec != DM_MENU_REC_END; rec += 0x3C) {
        u32 h = gc_r32(rec + 4);
        if (h != 0xFFFFFFFFu) {
            call1(0x80090254u, (u32)(s32)(s16)h);
            gc_w32(rec + 4, 0xFFFFFFFFu);
        }
    }
    gc_w32(DM_MENU_REC_END, 0);
}

/* 0x800C92DC(f12 = (s8 @0x80146114)/10, f14 = f32 @k) + 0x800C9194(6, 1):
 * a sound-volume refresh used on two entry paths (0x8038FFD8 has the same). */
static void volume_refresh(u32 kaddr)
{
    if (gc_rs8(0x80146108u + 0xE) < 0xD) {
        f32 v = (f32)gc_rs8(0x80146108u + 0xC) / 10.0f;
        callf2(0x800C92DCu, v, gc_rf32(kaddr));
        call2(0x800C9194u, 6, 1);
    }
}

/* ---- 0x80390418 main_menu_handler ----------------------------------------- */
void dm_main_menu_handler(void)
{
    if (gc_rs8(0x80157244u) == 0) gc_w8(0x801461F8u, 1);

    u32 latch = gc_r32(DM_GSTATE_LATCH);
    if (latch != 1) {
        if (gc_r32(DM_GSTATE) == latch) {
            gc_w32(DM_GSTATE_LATCH, 1);
        } else {
            if (!(latch & 0x7C0000u)) volume_refresh(0x803B9400u);
            dm_set_next_state(0x20);
            return;
        }
    }

    if (gc_rs8(DM_MENU_READY) == 0) call0(0x8038FFD8u);     /* screen setup */
    if (!dm_main_item_active(gc_rs32(DM_MENU_SEL))) sel_next();

    /* leading run of connected controllers caps the player count */
    gc_w32(DM_PAD_COUNT, 0);
    for (u32 p = DM_PADS; p != DM_PADS + 0x40; p += 0x10) {
        if (gc_rs8(p) != 1) break;
        gc_w32(DM_PAD_COUNT, gc_r32(DM_PAD_COUNT) + 1);
    }
    {
        s32 cnt = gc_rs32(DM_PAD_COUNT);
        if (cnt < gc_rs16(DM_NPLAYERS)) gc_w16(DM_NPLAYERS, (u16)(cnt > 0 ? cnt : 1));
    }

    u32 edge = gc_r32(DM_ANY_EDGE);
    if (edge & DM_B_START) {                /* START always activates PLAYERS */
        call0(0x800B5FC4u);
        gc_w32(DM_MENU_SEL, 0);
        gc_w32(DM_MENU_ACTION, 1);
    } else if (edge & DM_B_A) {
        call0(0x800B5FC4u);
        gc_w32(DM_MENU_ACTION, 1);
    } else if (edge & DM_B_B) {
        call0(0x800B5FC4u);
        gc_w32(DM_MENU_ACTION, 2);
    } else if (edge & DM_B_DL) {            /* player count -1 (wraps to pad count) */
        call0(0x800B5F88u);
        if (gc_rs32(DM_MENU_SEL) == 0) {
            gc_w16(DM_NPLAYERS, (u16)(gc_rs16(DM_NPLAYERS) - 1));
            if (gc_rs16(DM_NPLAYERS) <= 0) gc_w16(DM_NPLAYERS, (u16)gc_r32(DM_PAD_COUNT));
        }
    } else if (edge & DM_B_DR) {            /* player count +1 (wraps to 1) */
        call0(0x800B5F88u);
        if (gc_rs32(DM_MENU_SEL) == 0) {
            gc_w16(DM_NPLAYERS, (u16)(gc_rs16(DM_NPLAYERS) + 1));
            if (gc_rs32(DM_PAD_COUNT) < gc_rs16(DM_NPLAYERS)) gc_w16(DM_NPLAYERS, 1);
        }
    } else if (edge & DM_B_DU) {
        call0(0x800B5F4Cu);
        sel_prev();
    } else if (edge & DM_B_DD) {
        call0(0x800B5F4Cu);
        sel_next();
    }

    call0(0x8038F79Cu);                     /* item animation / layout */

    if (gc_rs8(0x80157244u) != 0) {         /* forced exit back to state 4 */
        menu_teardown();
        gc_w8(DM_MENU_READY, 0);
        dm_set_next_state(4);
    } else if (gc_r32(DM_MENU_ACTION) != 0) {
        menu_teardown();
        s32 act = gc_rs32(DM_MENU_ACTION);
        gc_w8(DM_MENU_READY, 0);
        if (act == 1) {
            u32 sel = gc_r32(DM_MENU_SEL);
            if (sel < 10) switch (sel) {    /* jump table 0x803B9404 */
            case DM_ITEM_PLAYERS:    dm_set_next_state(0x20); break;
            case DM_ITEM_RECORDS:    dm_set_next_state(0x2000); break;
            case DM_ITEM_OPTIONS:    dm_set_next_state(0x200); break;
            case DM_ITEM_AUDIO:      dm_set_next_state(0x800); break;
            case DM_ITEM_VIDEO:      dm_set_next_state(0x1000); break;
            case DM_ITEM_WEBSITE:    break;   /* empty case: menu just rebuilds */
            case DM_ITEM_CHEATS:     dm_set_next_state(0x08000000u); break;
            case DM_ITEM_DEBUG:      dm_set_next_state(0x10000000u); break; /* no handler */
            case DM_ITEM_PATHEDITOR: break;   /* empty case: menu just rebuilds */
            case DM_ITEM_EXIT:
                call0(0x800C87F4u);           /* sound cmd 1 (stop music) */
                call0(0x800C878Cu);           /* sound cmd 7 (stop all voices) */
                call0(0x800EE7ACu);           /* empty function (jr ra) */
                break;
            }
        } else if (act == 2) {
            dm_set_next_state(4);
        }
        gc_w32(DM_MENU_ACTION, 0);
    }

    if (gc_rs8(DM_CHEATS_UNLOCK) == 0) gc_w8(DM_CHEATS_UNLOCK, (u8)dm_cheat_seq_step());
}

/* ---- 0x800C87F4 / 0x800C878C sound-thread command posts -------------------
 * Take the mutex queue 0x80142728, get a message from the pool (0x80091B00),
 * set its opcode byte (+2), release the mutex, send to the sound/loader
 * thread queue 0x801427A8 (thread 0x800992AC dispatches on +2 via
 * table 0x80123A8C; 1 = stop current music 0x80110240, 7 = stop all voices). */
static void snd_post(u8 op)
{
    call3(0x80007270u, 0x80142728u, 0, 1);          /* osRecvMesg BLOCK */
    u32 m = call0(0x80091B00u);
    gc_w8(m + 2, op);
    call3(0x800075E0u, 0x80142728u, 0, 0);          /* osSendMesg NOBLOCK */
    call3(0x800075E0u, 0x801427A8u, m, 0);
}
void dm_snd_cmd1(void) { snd_post(1); }
void dm_snd_cmd7(void) { snd_post(7); }

/* ---- 0x803A6A28 midway_screen_draw ----------------------------------------
 * UI element callback of the MIDWAY legal screen (game state 2, element
 * record 0x803B4280 "MIDWAY"). */
s32 dm_midway_screen_draw(u32 elem)
{
    (void)elem;                                     /* spilled, never read */
    callf1(0x800B65B4u, 0.0f);                      /* ui_text_frame_begin */
    call1(0x800B42F0u, 0);
    call1(0x800B41C0u, 0);
    call1(0x800ED764u, 2);
    call2(0x800B669Cu, 1, 1);
    call1(0x800B74A0u, 1);                          /* set_text_color(1) */
    {
        u32 a[7] = { 0xA0, 0xA5, 0x120, 0x6E, 0xFFFFFFFFu, 0,
                     gc_r32(gc_r32(DM_UI_CTX4) + 0x3A8) };          /* legal text */
        dm_call_hook(0x800BE078u, a, 7, 0, 0);
    }
    if (gc_r32(DM_P1_CUR) == (DM_B_CU | DM_B_CD | DM_B_CL | DM_B_CR)) {
        call1(0x800B74A0u, 0xE);
        u32 a[5] = { 0xD2, 0x1E, DM_BUILT_FMT, gc_r32(DM_BUILD_DATE), gc_r32(DM_BUILD_TIME) };
        dm_call_hook(0x800BE9E8u, a, 5, 0, 0);       /* printf-style text */
    }
    if (gc_rs8(0x80156994u) != 0) {                  /* expansion pak present */
        call1(0x800B74A0u, 0xE);
        call3(0x800B71D4u, 0xA0, 0xA, gc_r32(gc_r32(DM_UI_CTX4) + 0x398));
    }
    call2(0x800B669Cu, 0, 3);
    call1(0x800B41C0u, 1);
    call1(0x800ED764u, 0xFFFFFFFFu);
    callf1(0x800B65B4u, -1.0f);
    return 1;
}

/* ---- host helpers ---------------------------------------------------------- */
void dm_item_mask(s32 out[DM_ITEM_COUNT])
{
    for (int i = 0; i < DM_ITEM_COUNT; i++) out[i] = dm_main_item_active(i);
}

int dm_cheat_seq_decode(s32 idx, u32 held[20], u32 edge[20])
{
    u32 rec = DM_CHEAT_SEQS + (u32)idx * 0xA4u;
    int n = gc_r8(rec);
    if (n > 20) n = 20;
    for (int i = 0; i < n; i++) {
        held[i] = gc_r32(rec + 4 + 4u * (u32)i);
        edge[i] = gc_r32(rec + 0x54 + 4u * (u32)i);
    }
    return n;
}
