/*
 * cheats — cheat code matcher and the CHEATS screen of the front end.
 *
 * unl_cheat_code_step advances the button-code matcher for the current code record: each step needs the step's hold buttons held,
 * its press buttons newly pressed in the same frame and no other button; a wrong press resets to step 0, as does more than 1.0 s
 * between steps; it returns 1 on the frame the last step completes. unl_main_menu_code_tail feeds it from the main menu while the
 * CHEATS item is hidden. unl_cheats_screen is the per-frame handler of the cheats screen (state 0x2000): it mirrors 21 cheat values,
 * moves the selection with up/down, changes the selected cheat with left/right (toggles, or steps through 0..2 / 0..3 / fog colours),
 * reveals a cheat when its code is entered, and leaves with START/B. unl_circuit_progress opens the next circuit (and TRACK5/TRACK6)
 * for player 0 as soon as a circuit's standings show a placing, and records it in the session flags.
 *
 * ROM: 0x8038F648 (236 bytes)  unl_cheat_code_step
 * ROM: 0x803909C0 .. 0x803909DC  unl_main_menu_code_tail (part of 0x80390418)
 * ROM: 0x8039C910 (1844 bytes)  unl_cheats_screen
 * ROM: 0x8039B120 (244 bytes)  unl_circuit_progress
 */
#include "unlocks.h"
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

static u32 call(u32 fn, u32 a0, u32 a1, u32 a2, u32 a3)
{
    if (unl_call) return unl_call(fn, a0, a1, a2, a3);
    GC_STUB("unlocks: callee (sound / UI element / screen state) not wired; see references/unlocks-and-cheats.md");
    return 0;
}

/* cheat_code_step — 0x8038F648 (236 B).
 * Advances the button-code matcher for the record at *UNL_CODE_CUR.
 * Step i needs: every hold[i] bit held, every press[i] bit newly pressed in
 * the same frame, and no other button pressed or held. A wrong press resets
 * to step 0; more than 1.0 s between steps also resets. Returns 1 on the
 * frame the last step completes. */
s32 unl_cheat_code_step(void)
{
    u32 code = gc_r32(UNL_CODE_CUR);
    if (code == 0) return 0;
    u32 idx = gc_r32(UNL_CODE_IDX);
    if (idx != 0 && gc_rf32(UNL_CODE_DEADLINE) <= gc_rf32(UNL_TIMER_SEC)) {
        gc_w32(UNL_CODE_IDX, 0);
        idx = 0;
    }
    u32 press = gc_r32(code + idx * 4u + 0x54u);
    u32 hold  = gc_r32(code + idx * 4u + 4u);
    u32 edge  = gc_r32(UNL_IN_EDGE);
    u32 other = ~(press | hold);
    if (other & edge) { gc_w32(UNL_CODE_IDX, 0); return 0; }
    u32 held = gc_r32(UNL_IN_HELD);
    if ((held & hold) != hold) return 0;
    if ((edge & press) != press) return 0;
    if (other & held) return 0;
    gc_wf32(UNL_CODE_DEADLINE, gc_rf32(UNL_TIMER_SEC) + 1.0f);
    idx++;
    gc_w32(UNL_CODE_IDX, idx);
    return idx == gc_r8(code) ? 1 : 0;
}

/* tail of snd_listener_vectors_set 0x80390418 (0x803909C0..0x803909DC): while the
 * CHEATS item is hidden, every main-menu frame feeds the matcher armed with
 * record 21 (0x803B41D4, set up by 0x803903D0 on menu entry). */
void unl_main_menu_code_tail(void)
{
    if (gc_rs8(UNL_CHEAT_MENU_ON) != 0) return;
    gc_w8(UNL_CHEAT_MENU_ON, (u8)unl_cheat_code_step());
}

static void arm(s32 sel)
{
    gc_w32(UNL_CODE_CUR, UNL_CODE_TABLE + (u32)sel * UNL_CODE_STRIDE);
    gc_wf32(UNL_CODE_DEADLINE, 0.0f);
}

static void toggle_byte(u32 addr, u32 mirror)
{
    gc_w8(addr, (u8)(gc_rs8(addr) ^ 1));
    gc_w16(mirror, (u16)(s16)gc_rs8(addr));
}

static void step_byte(u32 addr, u32 mirror, s32 dir, s32 count)
{
    gc_w8(addr, (u8)(gc_rs8(addr) + dir));
    s32 v = gc_rs8(addr);
    if (v >= count) { gc_w8(addr, 0); v = gc_rs8(addr); }
    else if (v < 0) { gc_w8(addr, (u8)(count - 1)); v = gc_rs8(addr); }
    gc_w16(mirror, (u16)(s16)v);
}

static void leave(u32 state)
{
    u32 h = gc_r32(UNL_CS_HANDLE);
    if (h) { call(0x800B358Cu, h, 0, 0, 0); gc_w32(UNL_CS_HANDLE, 0); }
    call(0x800B557Cu, 0, 0, 0, 0);
    gc_w8(UNL_CS_INIT, 0);
    call(0x800B5570u, state, 0, 0, 0);
}

/* cheats_screen — 0x8039C910 (1844 B), screen state 0x2000 per frame.
 * Value mirror UNL_CHEAT_VALUE[i] (s16) for each cheat i; the real switches
 * are game globals:
 *   0 CAR COLLISIONS 0x8017A4D8   1 CONE MINES 0x8013FECC  2 CAR MINES 0x8013FECD
 *   3 TRACK ORIENTATION (mirror only, read by 0x800FB2C8)  4 AUTO-ABORT 0x801403D0
 *   5 SUPER SPEED 0x801427A1      6 INVINCIBLE 0x80142B00   7 INVISIBLE CAR 0x80140418
 *   8 INVISIBLE TRACK 0x8014061A  9 BRAKES 0x8013F2FC      10 SUPER TIRES 0x80142DB0 (==2)
 *  11 MASS 0x80143F1C (0..2)     12 SUICIDE MODE 0x8017A634 (0..2)
 *  13 BATTLE PAINT SHOP / 14 ALL CARS / 15 ALL TRACKS / 16 ALL PARTS (mirror only)
 *  17 RESURRECT IN PLACE 0x801407B0  18 FRAME SCALE 0x801613AB (0..3)
 *  19 TIRE SCALING 0x801407D0    20 FOG COLOR 0x801427A0 (0 or 18+k, k=1..8) */
void unl_cheats_screen(void)
{
    const u32 m = UNL_CHEAT_VALUE;

    if (gc_rs8(UNL_CS_INIT) == 0) {
        gc_w16(m + 0x00, (u16)(s16)gc_rs8(0x8017A4D8u));
        gc_w16(m + 0x02, (u16)(s16)gc_rs8(0x8013FECCu));
        gc_w16(m + 0x04, (u16)(s16)gc_rs8(0x8013FECDu));
        gc_w16(m + 0x08, (u16)(s16)gc_rs8(0x801403D0u));
        gc_w16(m + 0x0A, (u16)(s16)gc_rs8(0x801427A1u));
        gc_w16(m + 0x0C, (u16)(s16)gc_rs8(0x80142B00u));
        gc_w16(m + 0x0E, (u16)(s16)gc_rs8(0x80140418u));
        gc_w16(m + 0x10, (u16)(s16)gc_rs8(0x8014061Au));
        gc_w16(m + 0x12, (u16)(s16)gc_rs8(0x8013F2FCu));
        gc_w16(m + 0x14, gc_rs8(0x80142DB0u) == 2);
        gc_w16(m + 0x16, (u16)(s16)gc_rs8(0x80143F1Cu));
        gc_w16(m + 0x18, (u16)(s16)gc_rs8(0x8017A634u));
        gc_w16(m + 0x22, (u16)(s16)gc_rs8(0x801407B0u));
        gc_w16(m + 0x24, (u16)(s16)gc_rs8(0x801613ABu));
        gc_w16(m + 0x28, (u16)(s16)gc_rs8(0x801427A0u));
        gc_w16(m + 0x26, (u16)(s16)gc_rs8(0x801407D0u));
        s16 fog = gc_rs16(m + 0x28);
        if (fog >= 9) gc_w16(m + 0x28, 0);        /* raw byte, no -18 here (ROM quirk) */
        else if (fog < 0) gc_w16(m + 0x28, 8);
        call(0x800B8374u, 0, 0, 0, 0);
        gc_w32(UNL_CS_HANDLE, call(0x800B37E8u, 0, 0, 0x803B3068u, 1));
        gc_w32(UNL_CS_SEL, 0);
        gc_w32(UNL_CS_EXIT, 0);
        arm(gc_rs32(UNL_CS_SEL));
        gc_w32(UNL_CODE_IDX, 0);
        gc_w8(UNL_CS_INIT, 1);
    }

    u32 edge = gc_r32(UNL_IN_EDGE);
    if (edge & (UNL_B_START | UNL_B_B)) {
        call(0x80092360u, (edge & UNL_B_START) ? 0x2Eu : 0x26u, 0, 1, 0);
        gc_w32(UNL_CS_EXIT, 2);
        edge = gc_r32(UNL_IN_EDGE);
    } else {
        u32 ud = gc_r32(UNL_IN_UPDN);
        if (ud & (UNL_B_DU | UNL_B_DD)) {
            s32 sel;
            if (ud & UNL_B_DU) {
                call(0x80092360u, 0x28, 0, 1, 0);
                sel = gc_rs32(UNL_CS_SEL) - 1;
                gc_w32(UNL_CS_SEL, (u32)sel);
                if (sel < 0) { sel = 20; gc_w32(UNL_CS_SEL, 20); }
            } else {
                call(0x80092360u, 0x27, 0, 1, 0);
                sel = gc_rs32(UNL_CS_SEL) + 1;
                gc_w32(UNL_CS_SEL, (u32)sel);
                if (sel >= 21) { gc_w32(UNL_CS_SEL, 0); sel = 0; }
            }
            arm(sel);
            edge = gc_r32(UNL_IN_EDGE);
            gc_w32(UNL_CODE_IDX, 0);
        }
    }

    s32 sel = gc_rs32(UNL_CS_SEL);
    if ((edge & (UNL_B_DL | UNL_B_DR)) && gc_rs8(UNL_CHEAT_REVEALED + (u32)sel)) {
        s32 dir = (edge & UNL_B_DL) ? -1 : 1;
        call(0x800B5F88u, 0, 0, 0, 0);
        sel = gc_rs32(UNL_CS_SEL);
        if ((u32)sel < 21) {
            switch (sel) {
            case 0:  toggle_byte(0x8017A4D8u, m + 0x00); break;
            case 1:  toggle_byte(0x8013FECCu, m + 0x02); break;
            case 2:  toggle_byte(0x8013FECDu, m + 0x04); break;
            case 3:  gc_w16(m + 0x06, (u16)(gc_rs16(m + 0x06) ^ 1)); break;
            case 4:  toggle_byte(0x801403D0u, m + 0x08); break;
            case 5:  toggle_byte(0x801427A1u, m + 0x0A); break;
            case 6:  toggle_byte(0x80142B00u, m + 0x0C); break;
            case 7:  toggle_byte(0x80140418u, m + 0x0E); break;
            case 8:  toggle_byte(0x8014061Au, m + 0x10); break;
            case 9:  toggle_byte(0x8013F2FCu, m + 0x12); break;
            case 10:
                gc_w8(0x80142DB0u, gc_rs8(0x80142DB0u) == 0 ? 2 : 0);
                gc_w16(m + 0x14, gc_rs8(0x80142DB0u) == 2);
                break;
            case 11: step_byte(0x80143F1Cu, m + 0x16, dir, 3); break;
            case 12: step_byte(0x8017A634u, m + 0x18, dir, 3); break;
            case 13: gc_w16(m + 0x1A, (u16)(gc_rs16(m + 0x1A) ^ 1)); break;
            case 14: gc_w16(m + 0x1C, (u16)(gc_rs16(m + 0x1C) ^ 1)); break;
            case 15: gc_w16(m + 0x1E, (u16)(gc_rs16(m + 0x1E) ^ 1)); break;
            case 16: gc_w16(m + 0x20, (u16)(gc_rs16(m + 0x20) ^ 1)); break;
            case 17: toggle_byte(0x801407B0u, m + 0x22); break;
            case 18: step_byte(0x801613ABu, m + 0x24, dir, 4); break;
            case 19: toggle_byte(0x801407D0u, m + 0x26); break;
            case 20: {
                const u32 b = 0x801427A0u;
                s32 v = gc_rs8(b);
                gc_w8(b, v < 19 ? 0 : (u8)(v - 18));
                gc_w8(b, (u8)(gc_rs8(b) + dir));
                v = gc_rs8(b);
                if (v >= 9) { gc_w8(b, 0); v = gc_rs8(b); }
                else if (v < 0) { gc_w8(b, 8); v = gc_rs8(b); }
                gc_w16(m + 0x28, (u16)(s16)v);
                if (v != 0) gc_w8(b, (u8)(v + 18));
                break;
            }
            }
        }
    }

    if (gc_rs8(UNL_CHEAT_REVEALED + (u32)sel) == 0) {
        s32 ok = unl_cheat_code_step();
        gc_w8(UNL_CHEAT_REVEALED + gc_r32(UNL_CS_SEL), (u8)ok);
    }

    if (gc_rs8(UNL_ABORT_FLAG)) { leave(4); return; }
    if (gc_r32(UNL_CS_EXIT)) leave(0x10);
}

/* circuit_progress — 0x8039B120 (244 B, ovl1). Applied when a circuit's
 * standings are shown: placing in circuit k opens circuit k+1 for player 0
 * immediately (and TRACK5 / TRACK6), recording it in UNL_CIRC_SESSION so
 * unl_recompute keeps it. Circuit state record = *(0x803BAD90):
 * +4 u8, +8 s8 (circuit level reached), +9 s8. */
void unl_circuit_progress(void)
{
    u32 v1 = gc_r32(0x803BAD90u);
    s32 v0 = gc_rs8(v1 + 9) < gc_rs8(0x80154640u);
    if (v0) v0 = gc_r8(v1 + 4) != 0;
    gc_w8(0x803B3424u, (u8)v0);
    gc_w8(0x803B3428u, gc_r8(v1 + 4));
    s32 a0 = gc_rs8(v1 + 8);
    if (a0 > 0) {
        gc_w8(UNL_CIRCUITS + 1, 1);
        gc_w8(UNL_TRACKS + 4, 1);
        gc_w8(UNL_CIRC_SESSION + 1, 1);
        a0 = gc_rs8(v1 + 8);
    }
    if (a0 >= 2 && gc_rs8(UNL_EXPANSION) != 0) {
        gc_w8(UNL_CIRCUITS + 2, 1);
        gc_w8(UNL_TRACKS + 5, 1);
        gc_w8(UNL_CIRC_SESSION + 2, 1);
        a0 = gc_rs8(v1 + 8);
    }
    s32 exp = gc_rs8(UNL_EXPANSION);
    if (a0 == 3) {
        gc_w8(UNL_CIRCUITS + 3, 1);
        gc_w8(UNL_CIRC_SESSION + 3, 1);
    }
    if (exp == 0 && gc_rs8(v1 + 8) == 2) gc_w8(0x803B3424u, 0);
}
