/*
 * battle_hud — battle HUD drawing: ammo counters, HUD set-up and the scoreboard.
 *
 * b_80393518_ammo_hud prints each viewport's ammo count (when its player holds a weapon
 * with ammo >= 0) at the per-layout positions, with a black shadow at (+1,+1), font
 * size 10; it returns 1. b_803925D0_hud_setup runs once at race start: in battle it
 * starts the HUD script, in stunt mode it sizes one box per player from "8888888" and
 * attaches it; both reset the hit-event ring and the viewports' HUD slot tables.
 * b_803936A8_scoreboard_hud draws every player's score and plays the queued hit-event
 * animations (a marker flying over 40 frames; self-hits and kills show a message, with
 * the victim's name for three or more players); a finished entry adds its value to the
 * score matrix and the player's score. Frames only advance while not paused.
 *
 * ROM: 0x80393518 (400 bytes)  b_80393518_ammo_hud
 * ROM: 0x803925D0 (708 bytes)  b_803925D0_hud_setup
 * ROM: 0x803936A8 (1164 bytes)  b_803936A8_scoreboard_hud
 */
#include "battle.h"
#include "bx_ext.h"

/* ------------------------------------------------------------------------
 * 0x80393518, 400 B, hand. Ammo counters: for each of s16 D_80151AD0
 * viewports whose player holds a weapon (+0x384 != 8) with ammo >= 0, print
 * the ammo with format 0x80394AB0 at the per-layout position table
 * 0x803941D0 (rows of 16 B by viewport count, 4 B per viewport: s16 x, y),
 * black shadow at (+1,+1) then colour 1. Font size 10. Returns 1.
 * The argument is unused (spilled only). Validation: cases 93518_*.
 * ------------------------------------------------------------------------ */
s32 b_80393518_ammo_hud(u32 unused)
{
    s32 n, s0;
    u32 buf = bx_scratch_alloc(32);
    (void)unused;
    ext_800B65B4_text_begin(0.0f);
    ext_800B42F0_font_size(10);
    ext_800B669C(1, 1);
    n = BS16(0x80151AD0u);
    for (s0 = 0; s0 < n; s0 = (s16)(s0 + 1)) {
        u32 pl = player_addr(s0), e;
        s32 ammo, x, y;
        if (BS8(pl + PL_WEAPON) == 8) continue;
        ammo = BS8(pl + PL_AMMO);
        e = 0x803941D0u + (u32)(n * 16) + (u32)(s0 * 4);
        x = BS16(e - 0x10);
        y = BS16(e - 0xE);
        if (ammo < 0) continue;
        ext_800B4360_sprintf(buf, 0x80394AB0u, (u32)ammo);
        ext_800B74A0_text_color(0);
        ext_800B71D4_draw_text((s16)(x + 1), (s16)(y + 1), buf);
        ext_800B74A0_text_color(1);
        ext_800B71D4_draw_text((s16)x, (s16)y, buf);
        n = BS16(0x80151AD0u);
    }
    ext_800B669C(0, 3);
    ext_800B65B4_text_begin(-1.0f);
    return 1;
}

/* ------------------------------------------------------------------------
 * 0x803925D0, 708 B, hand. HUD setup at race start (game caller 0x800F02D8),
 * once (guard: handle 0x80395ED4). Battle (gm 6): start script 0x80393DE8.
 * Gm 4: font size by viewport count (10/11/12), one box per player sized
 * from "8888888" (0x800B3FA4 + 8 by 0x800B3F50 + 4) at layout table
 * 0x80393F50 (32-B rows by viewport count), attached to 0x80394250+8i /
 * 0x80394254+8i, then script 0x80393B84. Always: reset the hit-event ring
 * (0x80395ED0 + four entries) and the four viewports' HUD slot tables
 * (cf. teardown 0x8039244C). Validation: cases 925D0_*.
 * ------------------------------------------------------------------------ */
void b_803925D0_hud_setup(void)
{
    s32 gm;
    u32 a3, t0, t1, t2;
    if (BU32(0x80395ED4u) != 0) return;
    gm = BS32(0x8014A110u);
    if (gm == 6) {
        WU32(0x80395ED4u, ext_800B37E8(0, 0, 0x80393DE8u, 10));
    } else if (gm == 4) {
        s32 nv = BS16(0x80151AD0u), w, h, s4, s5, i;
        if (nv == 1) ext_800B42F0_font_size(10);
        else if (nv == 2) ext_800B42F0_font_size(11);
        else ext_800B42F0_font_size(12);
        w = ext_800B3FA4_text_width(0x80394A80u /* "8888888" */, -1) + 8;
        h = ext_800B3F50_line_height() + 4;
        s4 = w / 2;
        s5 = h / 2;
        for (i = 0; i < BS16(0x8014A108u); i++) {
            u32 row = 0x80393F50u + (u32)(BS16(0x80151AD0u) * 32) + (u32)(i * 8);
            s32 x = BS32(row - 0x20), y = BS32(row - 0x1C);
            u32 v = ext_800B3B4C(x - s4, y - s5, x + s4, y + s5, 0x80, 0, (u32)(i * 16), 1);
            ext_800DC794(v, 0x80394250u + (u32)(i * 8), 0x80394254u + (u32)(i * 8));
        }
        WU32(0x80395ED4u, ext_800B37E8(0, 0, 0x80393B84u, 0x11));
    }
    WU8(0x80395ED0u, 0);
    WU8(0x80395E70u, 0);
    WU8(0x80395E88u, 0);
    WU8(0x80395EA0u, 0);
    WU8(0x80395EB8u, 0);
    for (a3 = 0x803950C0u, t0 = 0x80395C00u, t1 = 0x80395CD0u, t2 = 0x80395DA0u;
         a3 != 0x80395C00u; a3 += 0x2D0, t0 += 0x34, t1 += 0x34, t2 += 0x34) {
        u32 k;
        WU16(t0, 8); WU16(t0 + 2, 0xFFFF);
        WU16(t1, 0); WU16(t1 + 2, 0xFFFF);
        WU16(t2, 0xFFFF);
        for (k = 0; k < 10; k++) { WU16(a3 + k * 0x48, 11); WU16(a3 + k * 0x48 + 2, 0xFFFF); }
    }
}

/* ------------------------------------------------------------------------
 * 0x803936A8, 1,164 B, hand. Battle scoreboard: each player's score
 * (+0x3A3, format 0x80394AF0 via libc sprintf 0x80004990) at layout
 * 0x803940D0, then the four hit-event animations queued by 0x803914B4
 * (ring 0x80395E70, 24 B): the marker flies from (+4,+8) to (+0xC,+0x10)
 * over 40 frames (x = ((to-from)/40)*t + from, truncated); self-hits draw
 * 0x80394AF4, others 0x80394AF8 plus the victim's name (3+ players, team
 * colour 0x801146AC); at t >= 41 the entry retires, adding its value to the
 * score matrix (0x800F7E30) and the player's score. Frames only advance
 * while not paused (D_80142690 == 0 && D_801170FC == 0). Returns 1.
 * Validation: cases 936A8_*.
 * ------------------------------------------------------------------------ */
static void draw_shadowed(s32 x, s32 y, u32 str)
{
    ext_800B74A0_text_color(0);
    ext_800B71D4_draw_text((s16)(x + 1), (s16)(y + 1), str);
    ext_800B74A0_text_color(1);
    ext_800B71D4_draw_text((s16)x, (s16)y, str);
}

s32 b_803936A8_scoreboard_hud(u32 unused)
{
    u32 buf = bx_scratch_alloc(32), e, pl;
    s32 i;
    (void)unused;
    ext_800B65B4_text_begin(0.0f);
    ext_800B42F0_font_size(10);
    ext_800B669C(1, 1);
    for (i = 0, pl = PLAYER_ARRAY; i < BS16(0x8014A108u); i++, pl += PLAYER_SIZE) {
        u32 row = 0x803940D0u + (u32)(BS16(0x80151AD0u) * 32) + (u32)(i * 8);
        s32 x = BS32(row - 0x20), y = BS32(row - 0x1C);
        ext_80004990_sprintf(buf, 0x80394AF0u, (u32)BS8(pl + PL_3A3));
        draw_shadowed(x, y, buf);
    }
    for (e = 0x80395E70u; e != 0x80395ED0u; e += 0x18) {
        s32 t;
        if (BS8(e) == 0) continue;
        t = BS8(e + 1);
        if (t >= 0x29) {
            s32 v = BS8(e + 0x14);
            u32 who;
            WU8(e, 0);
            if (v > 0) {
                ext_800F7E30(BS8(e + 3), BS8(e + 2), (s8)v);
                v = BS8(e + 0x14);
            }
            who = player_addr(BS8(e + 3));
            WU8(who + PL_3A3, (u32)(BS8(who + PL_3A3) + v));
            continue;
        }
        {
            f32 f0 = BF32(e + 4), f12 = BF32(e + 8), f2 = (f32)t;
            s32 x = trunc_w(((BF32(e + 0xC) - f0) / 40.0f) * f2 + f0);
            s32 y = trunc_w(((BF32(e + 0x10) - f12) / 40.0f) * f2 + f12);
            if (BS8(e + 3) == BS8(e + 2)) {
                u32 row;
                ext_800B74A0_text_color(1);
                ext_800B71D4_draw_text((s16)x, (s16)y, 0x80394AF4u);
                row = 0x80115F28u + (u32)(BS16(0x80151AD0u) * 32) + (u32)(BS8(e + 2) * 8);
                x = BS32(row - 0x20); y = BS32(row - 0x1C);
                if (!(BS16(0x8014A108u) < 3)) {
                    ext_800B42F0_font_size(11);
                    ext_800B74A0_text_color(0);
                    ext_800B71D4_draw_text((s16)(x + 1), (s16)(y + 1), BU32(BU32(0x8017A4E4u) + 0x6C));
                    ext_800B74A0_text_color(1);
                    ext_800B71D4_draw_text((s16)x, (s16)y, BU32(BU32(0x8017A4E4u) + 0x6C));
                }
            } else {
                u32 row, nm;
                ext_800B74A0_text_color(1);
                ext_800B71D4_draw_text((s16)x, (s16)y, 0x80394AF8u);
                nm = BU32(0x8014A160u + (u32)(BS8(e + 3) * 76));
                row = 0x80115F28u + (u32)(BS16(0x80151AD0u) * 32) + (u32)(BS8(e + 2) * 8);
                x = BS32(row - 0x20); y = BS32(row - 0x1C);
                ext_800B4360_sprintf(buf, BU32(BU32(0x8017A4E4u) + 0x70), BU32(nm) + 0x14);
                if (!(BS16(0x8014A108u) < 3)) {
                    ext_800B42F0_font_size(11);
                    ext_800B74A0_text_color(0);
                    ext_800BE078((s16)(x + 1), (s16)(y + 1), 0x90, 0x6E, 0xFFFFFFFFu, 0, buf);
                    ext_800B74A0_text_color(BU32(0x801146ACu + (u32)(BS8(CAR_TEAM_TABLE + (u32)BS8(e + 3)) * 4)));
                    ext_800BE078((s16)x, (s16)y, 0x90, 0x6E, 0xFFFFFFFFu, 0, buf);
                }
            }
            if (BS8(0x80142690u) == 0 && BU32(0x801170FCu) == 0)
                WU8(e + 1, (u32)(BS8(e + 1) + 1));
        }
    }
    ext_800B669C(0, 3);
    ext_800B65B4_text_begin(-1.0f);
    return 1;
}
