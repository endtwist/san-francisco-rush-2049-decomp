/* gamecore/frontend/fe10_mainui.c — main image: the name-entry board of the
 * players screen (0x800D91A0, called once per frame by the game loop while the
 * players screen 0x20 runs, and in the race states) and its IPA statics, hand-ported 1:1 from the ROM
 * disassembly (tools/playable/mdis.py ADDR fn --dump dumps/load10/emu/c02_track.bin.gz),
 * lane fedraw (docs/076 sec. 11). Every ROM store and call is kept in ROM
 * order; every value is read from the mirror (no ROM data compiled in; float
 * immediates are the code's own lui constants). Registered with origin 'h'
 * (main image) by gamecore/ported/hand/fe10_adapters.c.
 *
 * Implicit interfaces (IDO IPA statics; explicit C parameters here, oracle
 * argregs / IPA maps):
 *   0x800D816C fe_mainui_board(t2)    t2 = player (s8). Frame 0xE8; it writes
 *              its caller's frame words sp+0 (t2) / sp+3 (byte) and reads sp+3
 *              back; clobbers s0..s7, fp and f20..f30 without saving (the
 *              caller re-loads / saves them).
 *   0x800D8C58 fe_mainui_setup(p)     p = the byte at the caller's sp+3 (the
 *              caller stores the player word at its sp+0). Frame 0x70.
 *   0x800D7D40 fe_mainui_clear(s4)    s4 = player (s8). Frame 0x18; stores s4
 *              into the caller's sp+0 (its home slot sp+0x18).
 *   0x800D7DC4 fe_mainui_close()      o32, no inputs.
 *
 * Data (main-image bss / data, read from the mirror):
 *   0x80113ED4 s8 set-up flag   0x80113ED8 board sound handle   0x80113EDC done/exit word
 *   0x801174B4 game state (mask 0x7C03FFFE = a front-end state; 0x7C0000 = the race states)
 *   0x80151AD0 s16 player count  0x8015418C s8[4] board active per player
 *   0x8014A10C s8[4] board shown last frame  0x8014A0F8 s16[4] cursor column (0..11)
 *   0x8014A100 s16[4] first shown column  0x8014A10A s16 columns shown
 *   0x80149DA8 10 x s8[4] duplicate-letter marks  0x80149DD4 s8[4] "has duplicates"
 *   0x8014A118 0x4C-byte player records (+1 u8 profile, +4 pad edge word, +0x48 car node)
 *   0x8013C068 10-byte name per profile   0x80146150 profile pointers
 *   0x80111998 0x440-byte board per player: 17 0x40-byte column records
 *              (+0 string id, +4 object handle, +6 its s16, +8 f32 lift, +0xC
 *              transform, +0x30..0x38 f32 x/y/z, +0x3C u8 alpha), +0x304/+0x306
 *              the cursor object, +0x30C/+0x330 its transform / position,
 *              +0x346/+0x34C, +0x386/+0x3C6/+0x3CC, +0x40C the header objects,
 *              +0x388 f32 cursor spin, +0x3B0..0x3B8 f32 board origin
 *   0x80154618 s32[4] board built   0x80154630 s32[4] snap   0x80154648 /
 *   0x80154FC0 f32[4] scroll speeds
 *   0x80112A98..0x80112AB4 f32 layout (scale, spacing, x0, x1, y0, y1, depth, z)
 *
 * Behaviour of 0x800D91A0 (frame 0xF0, saves s0..s7, fp, f20..f30):
 *   Set-up (s8 0x80113ED4 == 0): in a front-end state, return unless some
 *   player's board is active (byte == 1); in a race state one ambient sound per player
 *   (0x800B3B4C, rows of 0x80113EE0 + 0x60 x (count - 1), 0x18 apart) and the
 *   shown flags of the absent players cleared. 0x800D9058; the board sound
 *   (0x800B37E8: front end 0x80112AB8 / 0x51, one player 0x8011361C / 0x15, else
 *   0x80113910 / 0x29); the layout floats by player count; done word = 0; set
 *   up = 1.
 *   Per player 0..3 (profile byte != 5): inactive -> in states 0x7C0000 with
 *   pad bit 2 the board becomes active; active -> first frame: cursor, scroll,
 *   marks cleared, the profile's name copied to the edit buffer (0x80007C68)
 *   and in a front-end state the board objects built (0x800D8C58); every
 *   frame the board update 0x800D816C, the cursor kept on a valid column,
 *   D-up / D-down (0x400 / 0x800) move it (sounds 0x28 / 0x27), the scroll
 *   window, on column 11 A (2) fills the name (sound 0x2B, 0x800C77C4), else
 *   left / right (0x1000 / 0x2000, sounds 0x29 / 0x2C) step the letter
 *   (0..0x19, until 0x800D8078 accepts it) or on column 10 the car colour
 *   (+0x2B of the car record, 0..2); duplicate letters marked (8 ~ 0x15,
 *   9 ~ 0x16; 0x13 / 0x19 ignored); then the board closes when the car's
 *   record says so (front-end state) or on A / START (5) with no duplicates (sound
 *   0x2A on duplicates): 0x800B5FC4, the name compared (0x800A1910) and the
 *   changed flag 0x80139300 [profile] set, 0x800D7E88 (0), board inactive,
 *   0x800D7D40, done word 2. The shown flag follows the active flag.
 *   End: an active board clears the done word; with the link flag
 *   0x80157244 or the done word set, 0x800D7DC4 and outside the front-end
 *   states 0x800B45BC (0), 0x800B4FB0 (1).
 *
 * fe10-mutate targets: mainui,mainui_board,mainui_setup,mainui_clear,mainui_close ; funcs: col_ok,cur_step,fe_mainui_frame,fe_mainui_board,fe_mainui_setup,fe_mainui_clear,fe_mainui_close */
#include "ported/rt/pp_rt.h"
#include <string.h>
#include <math.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define AF pp_af

#define STATE    0x801174B4u
#define SMASK    0x7C03FFFEu
#define NPL      0x80151AD0u
#define ACT      0x8015418Cu
#define SETUP    0x80113ED4u
#define SND      0x80113ED8u
#define DONE     0x80113EDCu
#define SHOWN    0x8014A10Cu
#define NCOLS    0x8014A10Au
#define LANG     0x80140BDCu
#define ORIGIN   0x8011418Cu
#define FTIME    0x8002EB94u
#define BOARD(p) (0x80111998u + 0x440u * (u32)(s32)(p))
#define LAY(o)   (0x80112A98u + (u32)(o))

void fe_mainui_board(u32 t2);
void fe_mainui_setup(u32 p);
void fe_mainui_clear(u32 s4);
void fe_mainui_close(void);

static f32 fbits(u32 w) { f32 f; memcpy(&f, &w, 4); return f; }

/* language column of the text lookups */
static u32 lang(void) { return (u32)(s32)(s8)(pp_ld_u8(LANG) - 1); }

/* 0x800D8154 on column a0 (the caller's sp+0 = s4 before every call), then the
 * column's extra test: the profile byte 0x80144036 + 0x304 x profile, else
 * column 10 is refused */
static int col_ok(u32 fp, u32 cur, u32 rec, u32 s4, s32 a0)
{
    pp_st_u32(fp + 0, s4);   /* the caller-frame word sp+0, as the ROM (frame) */
    if (CI(0x800D8154u, "i", "func_800D8154", 1, A((u32)a0)) == 0) return 0;
    if (pp_ld_s8(0x80144036u + 0x304u * pp_ld_u8(rec + 1)) != 0) return 1;
    return pp_ld_s16(cur) != 10;
}

/* move the cursor by d (wrap 0..11) until col_ok; with marks shown (s8 dup ==
 * 1) a column without a mark is skipped (except 11) */
static void cur_step(u32 fp, u32 cur, u32 sel, u32 dup, u32 rec, u32 s4, s32 d)
{
    for (;;) {
        s32 v = pp_ld_s8(dup);
        pp_st_s16(cur, (s16)(pp_ld_s16(cur) + d));
        s32 a0 = pp_ld_s16(cur);
        if (d > 0) {
            if (a0 >= 12) { pp_st_s16(cur, 0); a0 = pp_ld_s16(cur); }
        } else if (a0 < 0) { pp_st_s16(cur, 11); a0 = pp_ld_s16(cur); }
        if (v == 1 && pp_ld_s8(sel + (u32)a0) == 0 && a0 != 11) continue;
        if (col_ok(fp, cur, rec, s4, a0)) return;
    }
}

void fe_mainui_frame(void)
{
    PP_FRAME_ROM(fp, 0xF0);
    s32 n;
    if (pp_ld_s8(SETUP) == 0) {
        if (pp_ld_u32(STATE) & SMASK) {
            n = pp_ld_s16(NPL);
            s32 a0 = 1;
            if (n > 0) {
                u32 v1 = ACT, end = (u32)n + ACT;
                do {
                    s32 b = pp_ld_s8(v1);
                    v1++;
                    if (b == 1) a0 = 0;
                } while (v1 < end);
            }
            if (a0 == 1) return;
        } else {
            n = pp_ld_s16(NPL);
            if (n > 0) {
                u32 s1 = 0;
                s32 k = 0;
                pp_st_s32(fp + 0xE8, 0);
                do {
                    u32 v0 = 0x80113EE0u + (u32)n * 0x60u + s1;
                    u32 a0 = pp_ld_u32(v0 - 0x60), a1 = pp_ld_u32(v0 - 0x5C);
                    u32 t9 = pp_ld_u32(v0 - 0x58), t6 = pp_ld_u32(v0 - 0x54);
                    CV(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, A(a0), A(a1), A(t9 + a0), A(t6 + a1), A(0xB0), A(0), A(0), A(0));
                    n = pp_ld_s16(NPL);
                    s1 += 0x18;
                    k++;
                    pp_st_s32(fp + 0xE8, k);
                } while (k < n);
            }
            if (n < 4) {
                u32 a0 = (u32)n + SHOWN;
                do { a0++; pp_st_u8(a0 - 1, 0); } while (a0 < SHOWN + 4);
            }
        }
        CV(0x800D9058u, "", "func_800D9058", 0);
        if (pp_ld_u32(STATE) & SMASK)
            pp_st_u32(SND, CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(0x80112AB8u), A(0x51)));
        else if (pp_ld_s16(NPL) == 1)
            pp_st_u32(SND, CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(0x8011361Cu), A(0x15)));
        else
            pp_st_u32(SND, CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(0x80113910u), A(0x29)));
        n = pp_ld_s16(NPL);
        if (n == 1) {
            pp_st_f32(LAY(0x00), 1.0f);
            pp_st_f32(LAY(0x04), pp_ld_f32(0x80124218u));
            pp_st_f32(LAY(0x08), 40.0f);
            pp_st_f32(LAY(0x0C), 0.0f);
            pp_st_f32(LAY(0x10), 120.0f);
        } else if (n == 2) {
            pp_st_f32(LAY(0x00), 1.0f);
            pp_st_f32(LAY(0x04), pp_ld_f32(0x8012421Cu));
            pp_st_f32(LAY(0x08), 40.0f);
            pp_st_f32(LAY(0x0C), 0.0f);
            pp_st_f32(LAY(0x10), 95.0f);
        } else {
            pp_st_f32(LAY(0x00), 1.0f);
            pp_st_f32(LAY(0x04), pp_ld_f32(0x80124220u));
            pp_st_f32(LAY(0x08), 40.0f);
            pp_st_f32(LAY(0x0C), -30.0f);
            pp_st_f32(LAY(0x10), 95.0f);
        }
        pp_st_f32(LAY(0x14), -120.0f);
        pp_st_f32(LAY(0x18), 300.0f);
        pp_st_f32(LAY(0x1C), 225.0f);
        pp_st_u32(DONE, 0);
        pp_st_u8(SETUP, 1);
    }

    u32 rec = 0x8014A118u;
    for (s32 i = 0; i < 4; i++, rec += 0x4C) {
        u32 a3 = pp_ld_u8(rec + 1);
        if (a3 == 5) continue;
        u32 act = (u32)i + ACT;
        if (pp_ld_s8(act) == 0) {
            if ((pp_ld_u32(STATE) & 0x7C0000u) == 0) continue;
            if ((pp_ld_u32(rec + 4) & 2) == 0) continue;
            pp_st_u8(act, 1);
            continue;
        }
        u32 top = 0x8014A100u + 2u * (u32)i;
        u32 shown = (u32)i + SHOWN;
        u32 cur = 0x8014A0F8u + 2u * (u32)i;
        u32 sel = 0x80149DA8u + 10u * (u32)i;
        u32 dup = 0x80149DD4u + (u32)i;
        pp_st_s32(fp + 0xE8, i);
        s32 last = 0;      /* sp+0xD8 */
        s32 t3 = 0;
        s32 closeq = 0;    /* sp+0xEC */
        if (pp_ld_s8(shown) == 0) {
            pp_st_s16(cur, 0);
            pp_st_s16(top, 0);
            pp_st_u8(sel + 1, 0);
            pp_st_u8(sel, 0);
            pp_st_u8(dup, 0);
            for (u32 v0 = sel + 2, t0 = 2; t0 != 10; v0 += 4, t0 += 4) {
                pp_st_u8(v0 + 1, 0);
                pp_st_u8(v0 + 2, 0);
                pp_st_u8(v0 + 3, 0);
                pp_st_u8(v0, 0);
            }
            u32 car = pp_ld_u32(rec + 0x48);
            if (car != 0)
                CI(0x80007C68u, "iii", "memcpy", 3, A(a3 * 10u + 0x8013C068u), A(pp_ld_u32(car) + 0x21), A(10));
            else
                CI(0x80007C68u, "iii", "memcpy", 3, A(a3 * 10u + 0x8013C068u), A(pp_ld_u32(0x80146150u + 4u * a3) + 0x21), A(10));
            if (pp_ld_u32(STATE) & SMASK) {
                pp_st_u32(fp + 0, (u32)i);   /* the player word at sp+0 (frame) */
                CV(0x800D8C58u, "i", "fe_mainui_setup", 1, A((u32)i));
            }
        }
        u32 s4 = (u32)(s32)(s8)i;   /* lb sp+0xEB: the low byte of the player word */
        CV(0x800D816Cu, "i", "fe_mainui_board", 1, A((u32)(s32)(s8)s4));
        u32 t2 = 0x8013C068u + 10u * pp_ld_u8(rec + 1);
        s32 a0 = pp_ld_s16(cur);
        /* the cursor on a valid column (979C) */
        if ((pp_ld_s8(dup) == 1 && pp_ld_s8(sel + (u32)a0) == 0 && a0 != 11) || !col_ok(fp, cur, rec, s4, a0))
            cur_step(fp, cur, sel, dup, rec, s4, 1);
        if (pp_ld_u32(rec + 4) & 0x400) {
            (void)CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x28), A(0), A(1), A(0));
            cur_step(fp, cur, sel, dup, rec, s4, -1);
        }
        if (pp_ld_u32(rec + 4) & 0x800) {
            (void)CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x27), A(0), A(1), A(0));
            cur_step(fp, cur, sel, dup, rec, s4, 1);
        }
        /* scroll: the column where N valid columns end, counted from the right */
        s32 t0 = 11;
        for (;;) {
            pp_st_u32(fp + 0, s4);   /* frame */
            if (CI(0x800D8154u, "i", "func_800D8154", 1, A((u32)t0)) != 0) {
                t3++;
                if (t3 == pp_ld_s16(NCOLS)) { last = t0; break; }
            }
            t0--;
            if (t0 < 0) break;
        }
        t3 = 0;
        a0 = pp_ld_s16(cur);
        t0 = 0;
        if (a0 > 0) {
            do {
                pp_st_u32(fp + 0, s4);   /* frame */
                if (CI(0x800D8154u, "i", "func_800D8154", 1, A((u32)t0)) != 0) t3++;
                a0 = pp_ld_s16(cur);
                t0++;
            } while (t0 < a0);
            t0 = 0;
        }
        s32 v0 = pp_ld_s16(top);
        s32 v1 = t3 - pp_ld_s16(NCOLS) + 2;
        if (v0 < v1) { pp_st_s16(top, (s16)v1); v0 = pp_ld_s16(top); }
        v1 = t3 - 1;
        if (v1 < v0) { pp_st_s16(top, (s16)v1); v0 = pp_ld_s16(top); }
        s32 t8 = last;
        if (t8 < v0) { v0 = t8; pp_st_s16(top, (s16)t8); }
        if (v0 < 0) pp_st_s16(top, 0);
        /* the edit */
        if (a0 == 11) {
            if (pp_ld_u32(rec + 4) & 2) {
                (void)CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x2B), A(0), A(1), A(0));
                CV(0x800C77C4u, "i", "func_800C77C4", 1, A(t2));
            }
        } else {
            u32 e = pp_ld_u32(rec + 4);
            if (e & 0x1000) {
                (void)CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x29), A(0), A(1), A(0));
                if (pp_ld_s16(cur) == 10) {
                    u32 c = pp_ld_u32(pp_ld_u32(rec + 0x48));
                    s32 v = (s8)(pp_ld_s8(c + 0x2B) - 1);
                    if (v < 0) v = 2;
                    pp_st_u8(c + 0x2B, (u8)v);
                } else {
                    do {
                        u32 q = t2 + (u32)(s32)pp_ld_s16(cur);
                        pp_st_u8(q, (u8)(pp_ld_s8(q) - 1));
                        q = (u32)(s32)pp_ld_s16(cur) + t2;
                        if (pp_ld_s8(q) < 0) pp_st_u8(q, 0x19);
                    } while (CI(0x800D8078u, "i", "func_800D8078", 1, A((u32)(s32)(s8)s4)) == 0);
                }
            } else if (e & 0x2000) {
                (void)CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x2C), A(0), A(1), A(0));
                if (pp_ld_s16(cur) == 10) {
                    u32 c = pp_ld_u32(pp_ld_u32(rec + 0x48));
                    s32 v = (s8)(pp_ld_s8(c + 0x2B) + 1);
                    if (v >= 3) v = 0;
                    pp_st_u8(c + 0x2B, (u8)v);
                } else {
                    do {
                        u32 q = t2 + (u32)(s32)pp_ld_s16(cur);
                        pp_st_u8(q, (u8)(pp_ld_s8(q) + 1));
                        q = (u32)(s32)pp_ld_s16(cur) + t2;
                        if (pp_ld_s8(q) >= 0x1A) pp_st_u8(q, 0);
                    } while (CI(0x800D8078u, "i", "func_800D8078", 1, A((u32)(s32)(s8)s4)) == 0);
                }
            }
        }
        /* duplicate letters (8 ~ 0x15, 9 ~ 0x16; 0x13 / 0x19 never count) */
        pp_st_u8(dup, 0);
        u32 vz = sel;
        do { t0++; vz++; pp_st_u8(vz - 1, 0); } while (t0 < 10);
        for (t0 = 0; t0 < 9; t0++) {
            for (s32 k = t0 + 1; k != 10; k++) {
                s32 c0 = pp_ld_s8(t2 + (u32)t0), c1 = pp_ld_s8(t2 + (u32)k);
                int same = c0 == c1 || (c0 == 0x15 && c1 == 8) || (c0 == 8 && c1 == 0x15)
                           || (c0 == 0x16 && c1 == 9) || (c0 == 9 && c1 == 0x16);
                if (!same || c0 == 0x13 || c0 == 0x19) continue;
                pp_st_u8(sel + (u32)t0, 1);
                pp_st_u8(sel + (u32)k, 1);
                pp_st_u8(dup, 1);
            }
        }
        /* closing */
        if (pp_ld_u32(STATE) & SMASK) {
            u32 c = pp_ld_u32(rec + 0x48);
            if (c != 0) {
                u32 o = pp_ld_u32(pp_ld_u32(c) + 8);
                if (o != 0 && pp_ld_s8(0x80144031u + 0x304u * pp_ld_u8(pp_ld_u32(o) + 0x10)) == 0)
                    closeq = 1;
            }
        }
        if (closeq != 0) {
            pp_st_u8(act, 0);
            CV(0x800D7D40u, "i", "fe_mainui_clear", 1, A(s4));
            pp_st_u32(DONE, 2);
        } else {
            u32 e = pp_ld_u32(rec + 4);
            if (e & 5) {
                s32 d = 0;
                for (t0 = 0; t0 != 10; t0++)
                    if (pp_ld_s8(sel + (u32)t0) == 1) d = 1;
                if (d == 1) {
                    (void)CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x2A), A(0), A(1), A(0));
                } else {
                    u32 k = pp_ld_u8(rec + 1);
                    CV(0x800B5FC4u, "i", "resource_type_select", 1, A(e));
                    if (k != 5) {
                        u32 c = pp_ld_u32(rec + 0x48);
                        u32 src = c != 0 ? pp_ld_u32(c) : pp_ld_u32(0x80146150u + 4u * k);
                        if (CI(0x800A1910u, "iii", "func_800A1910", 3, A(k * 10u + 0x8013C068u), A(src + 0x21), A(10)) != 0)
                            pp_st_u8(0x80139300u + k, 1);
                    }
                    CV(0x800D7E88u, "i", "drone_target_update", 1, A(0));
                    pp_st_u8(act, 0);
                    CV(0x800D7D40u, "i", "fe_mainui_clear", 1, A(s4));
                    pp_st_u32(DONE, 2);
                }
            }
        }
        pp_st_u8(shown, (u8)pp_ld_s8(act));
    }
    n = pp_ld_s16(NPL);
    if (n > 0) {
        u32 v1 = ACT, end = (u32)n + ACT;
        do {
            s32 b = pp_ld_s8(v1);
            v1++;
            if (b == 1) pp_st_u32(DONE, 0);
        } while (v1 < end);
    }
    if (pp_ld_s8(0x80157244u) == 0 && pp_ld_u32(DONE) == 0) return;
    CV(0x800D7DC4u, "", "fe_mainui_close", 0);
    if ((pp_ld_u32(STATE) & SMASK) == 0) {
        CV(0x800B45BCu, "i", "sound_handles_clear", 1, A(0));
        CV(0x800B4FB0u, "i", "func_800B4FB0", 1, A(1));
    }
}

/* 0x800D816C: the board update of player t2 (see the header) */
void fe_mainui_board(u32 t2)
{
    PP_FRAME_ROM(fp, 0xE8);
    s32 p = (s8)t2;
    u32 t3 = 4u * (u32)p;
    s32 built = pp_ld_s32(0x80154618u + t3);
    pp_st_u32(fp + 0xAC, pp_ld_u32(0x801140F0u));
    pp_st_u32(fp + 0xE8, t2);
    pp_st_u8(fp + 0xE7, 1);
    if (built == 0) return;
    u32 cur = 0x8014A0F8u + 2u * (u32)p;
    s32 cnt = 0, before = 0;
    for (s32 c = 0; c != 12; c++) {
        if (c == 8) continue;
        cnt++;
        if (c < pp_ld_s16(cur)) before++;
    }
    f32 f2 = (f32)(cnt - 1);
    f32 f14 = pp_ld_f32(LAY(0x10)), f4 = pp_ld_f32(LAY(0x14));
    f32 f12 = pp_ld_f32(LAY(0x08)), f18 = pp_ld_f32(LAY(0x04));
    f32 f8 = f2 * f12;
    f32 f0 = f14 - f4;
    f32 f10 = f8 * f18;
    u32 s5 = BOARD(p);
    f32 f24, f26;
    if (f0 < f10) {
        f24 = (f32)before;
        f26 = f14 - f24 * f0 / f2;
    } else {
        f24 = (f32)before;
        f26 = f14 - f24 * f12 * f18;
    }
    pp_st_u8(fp + 0xEB, (u8)p);
    CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0xC8), A(s5 + 0x3B0), A(12));
    f2 = pp_ld_f32(0x801241E8u);
    pp_st_f32(s5 + 0x388, pp_ld_f32(s5 + 0x388) + f2 * pp_ld_f32(FTIME));
    f0 = pp_ld_f32(s5 + 0x388);
    if (f2 < f0) pp_st_f32(s5 + 0x388, f0 - f2);
    f0 = pp_ld_f32(LAY(0x1C));
    f2 = pp_ld_f32(LAY(0x18));
    f18 = pp_ld_f32(LAY(0x04));
    f8 = pp_ld_f32(LAY(0x0C));
    f4 = f8 * f0;
    u32 snap = 0x80154630u + t3;
    f8 = -110.0f * f18;
    f10 = f26 * f0;
    s32 sn = pp_ld_s32(snap);
    pp_st_f32(s5 + 0x3B8, f0);
    pp_st_f32(s5 + 0x3B0, f4 / f2 + f8);
    pp_st_f32(s5 + 0x3B4, f10 / f2);
    f32 f20;
    if (sn == 0) {
        f20 = pp_ld_f32(fp + 0xCC);
        f32 f16 = pp_ld_f32(s5 + 0x3B4);
        f12 = fabsf(f16 - f20);
        u32 v0 = 0x80154648u + t3;
        f2 = pp_ld_f32(v0);
        if (f2 < f12 * 60.0f * f18 / 10.0f) {
            f2 = f12 * 60.0f * f18 / 10.0f;
            f32 f14b = 540.0f * f18;
            f0 = 180.0f * f18;
            pp_st_f32(v0, f2);
            if (f2 < f14b) pp_st_f32(v0, pp_ld_f32(v0));
            else pp_st_f32(v0, f14b);
            f2 = pp_ld_f32(v0);
            if (f0 < f2) { pp_st_f32(v0, f2); f2 = pp_ld_f32(v0); }
            else { pp_st_f32(v0, f0); f2 = pp_ld_f32(v0); }
        }
        if (f2 * pp_ld_f32(FTIME) + f20 < f16)
            pp_st_f32(s5 + 0x3B4, f2 * pp_ld_f32(FTIME) + f20);
        else if (f16 < f20 - f2 * pp_ld_f32(FTIME))
            pp_st_f32(s5 + 0x3B4, f20 - f2 * pp_ld_f32(FTIME));
        else
            pp_st_f32(v0, 180.0f * f18);
    }
    u32 s0 = s5 + 0x38C;
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(ORIGIN), A(s0), AF(f18 * pp_ld_f32(0x801241ECu)));
    CV(0x800B5940u, "fi", "func_800B5940", 2, AF(pp_ld_f32(s5 + 0x388)), A(s0));
    f32 f28 = pp_ld_f32(0x801241F0u);
    CV(0x800B5898u, "fi", "func_800B5898", 2, AF(f28), A(s0));
    f8 = pp_ld_f32(LAY(0x08));
    f10 = pp_ld_f32(LAY(0x04));
    u32 s1 = BOARD(pp_ld_s8(fp + 0xEB));
    f32 f22 = f24 * f8 * f10 + f26;
    f32 f30 = pp_ld_f32(0x801241F4u);
    f26 = 0.0f;
    u32 rot = s1 + 0xC, pos = s1 + 0x30, off = 0;
    f24 = pp_ld_f32(0x801241F8u);
    u32 s4 = 0;
    for (s32 s3 = 0; s3 != 12; s3++, s1 += 0x40, off += 0x40, pos += 0x40, rot += 0x40) {
        s32 lit = 1, vis = 1;
        if (s3 == pp_ld_s16(cur)) {
            f0 = pp_ld_f32(s1 + 8);
            if (f0 < f24) { pp_st_f32(s1 + 8, f0 + f30 * pp_ld_f32(FTIME)); f0 = pp_ld_f32(s1 + 8); }
            if (f24 < f0) pp_st_f32(s1 + 8, f24);
            if (pp_ld_u32(snap) != 0) pp_st_f32(s1 + 8, f24);
        } else {
            f0 = pp_ld_f32(s1 + 8);
            if (f26 < f0) { pp_st_f32(s1 + 8, f0 - f30 * pp_ld_f32(FTIME)); f0 = pp_ld_f32(s1 + 8); }
            if (f0 < f26) pp_st_f32(s1 + 8, f26);
            if (pp_ld_u32(snap) != 0) pp_st_f32(s1 + 8, f26);
        }
        CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0xC8), A(pos), A(12));
        f18 = pp_ld_f32(LAY(0x04));
        pp_st_f32(s1 + 0x34, f22);
        pp_st_f32(s1 + 0x30, -40.0f * f18 + pp_ld_f32(LAY(0x0C)));
        pp_st_f32(s1 + 0x38, pp_ld_f32(LAY(0x18)));
        if (s3 == 10) pp_st_f32(s1 + 0x30, pp_ld_f32(s1 + 0x30) - 20.0f * f18);
        else if (s3 == 11) pp_st_f32(s1 + 0x30, pp_ld_f32(s1 + 0x30) + 20.0f * f18);
        if (pp_ld_u32(snap) == 0) {
            f20 = pp_ld_f32(fp + 0xCC);
            f12 = pp_ld_f32(s1 + 0x34);
            f32 f16 = fabsf(f12 - f20);
            u32 v0 = 0x80154FC0u + t3;
            f2 = pp_ld_f32(v0);
            if (f2 < f16 * 60.0f / 10.0f) {
                f32 f14b = 540.0f * f18;
                f2 = f16 * 60.0f / 10.0f;
                f0 = 180.0f * f18;
                pp_st_f32(v0, f2);
                if (f2 < f14b) pp_st_f32(v0, pp_ld_f32(v0));
                else pp_st_f32(v0, f14b);
                f2 = pp_ld_f32(v0);
                if (f0 < f2) { pp_st_f32(v0, f2); f2 = pp_ld_f32(v0); }
                else { pp_st_f32(v0, f0); f2 = pp_ld_f32(v0); }
            }
            if (f2 * pp_ld_f32(FTIME) + f20 < f12) {
                pp_st_u8(fp + 0xE7, 0);
                pp_st_f32(s1 + 0x34, f2 * pp_ld_f32(FTIME) + f20);
            } else if (f12 < f20 - f2 * pp_ld_f32(FTIME)) {
                pp_st_u8(fp + 0xE7, 0);
                pp_st_f32(s1 + 0x34, f20 - f2 * pp_ld_f32(FTIME));
            }
        }
        CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(ORIGIN), A(rot), AF(f18));
        CV(0x800B5898u, "fi", "func_800B5898", 2, AF(pp_ld_f32(s1 + 8) - f28), A(rot));
        pp_st_u32(fp + 0x10, 1);
        if (f28 < pp_ld_f32(s1 + 8))
            s4 = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x80120270u), A(fp + 0xB2), A(0), A(lang()), A(1));
        else
            s4 = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x80120280u), A(fp + 0xB2), A(0), A(lang()), A(1));
        CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s1 + 6)), A(s4), A(0xFFFFFFFFu));
        f14 = pp_ld_f32(LAY(0x10));
        f18 = pp_ld_f32(LAY(0x04));
        f12 = pp_ld_f32(s1 + 0x34);
        f2 = pp_ld_f32(LAY(0x08)) * f18;
        if (f14 + f2 < f12) {
            pp_st_u8(s1 + 0x3C, 0);
        } else {
            f0 = pp_ld_f32(LAY(0x14));
            if (f12 < f0 - f2) pp_st_u8(s1 + 0x3C, 0);
            else if (f14 < f12) pp_st_u8(s1 + 0x3C, pp_f2i_u8(255.0f - (f12 - f14) * 255.0f / f2));
            else if (f12 < f0) pp_st_u8(s1 + 0x3C, pp_f2i_u8(255.0f - (f0 - f12) * 255.0f / f2));
            else pp_st_u8(s1 + 0x3C, 0xFF);
        }
        if (s3 == 8) lit = 0;
        if (lit == 0) pp_st_u8(s1 + 0x3C, 0);
        u32 obj = pp_ld_u32(s1 + 4);
        pp_st_u8(fp + 0xAF, pp_ld_u8(s1 + 0x3C));
        pp_st_u32(0x8012E73Cu + 0x44u * (u32)(s32)(s16)obj, pp_ld_u32(fp + 0xAC));
        if (s3 == 10) {
            u32 c = s5 + off;
            pp_st_f32(s5 + 0x330, pp_ld_f32(c + 0x30));
            pp_st_f32(s5 + 0x334, pp_ld_f32(c + 0x34));
            f32 f16 = pp_ld_f32(s5 + 0x330) + 180.0f * f18;
            pp_st_f32(s5 + 0x338, pp_ld_f32(c + 0x38));
            pp_st_f32(s5 + 0x330, f16);
            u32 s2 = s5 + 0x30C;
            CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(ORIGIN), A(s2), AF(f18));
            CV(0x800B5898u, "fi", "func_800B5898", 2, AF(pp_ld_f32(c + 8) - f28), A(s2));
            CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s5 + 0x306)), A(s4), A(0xFFFFFFFFu));
            pp_st_u32(0x8012E73Cu + 0x44u * (u32)(s32)pp_ld_s16(s5 + 0x306), pp_ld_u32(fp + 0xAC));
            obj = pp_ld_u32(s1 + 4);
        }
        if (s3 == 8) vis = 0;
        if (vis == 0 || pp_ld_u8(s1 + 0x3C) == 0) {
            CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(obj), A(1), A(15));
            if (s3 == 10) CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s5 + 0x304)), A(1), A(15));
            if (vis == 0) continue;
        } else {
            u32 m = 1u << (pp_ld_s8(fp + 0xEB) & 31);
            CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(obj), A(0), A(m));
            if (s3 == 10) CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(s5 + 0x304)), A(0), A(m));
        }
        f22 = f22 - pp_ld_f32(LAY(0x08)) * pp_ld_f32(LAY(0x04));
    }
    if (pp_ld_s8(fp + 0xE7) == 1) pp_st_f32(0x80154FC0u + t3, f26);
    pp_st_u32(snap, 0);
}

/* 0x800D8C58: build the board objects of player p (see the header) */
void fe_mainui_setup(u32 p32)
{
    PP_FRAME_ROM(fp, 0x70);
    s32 p = (s8)p32;   /* the byte at the caller's sp+3 */
    pp_st_u32(fp + 0x6C, pp_ld_u32(0x801140ECu));
    u32 s0 = BOARD(p);
    for (u32 k = 0; k != 0x440; k += 0x40, s0 += 0x40) {
        if (pp_ld_s32(s0 + 4) != -1) continue;
        u32 s1 = s0 + 0xC;
        u32 m = 1u << ((u32)p & 31);
        CV(0x8008D6B0u, "ii", "math_utility", 2, A(ORIGIN), A(s1));
        u32 s = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x8011196Cu + 4u * pp_ld_u32(s0))), A(0), A(lang()), A(1));
        u32 id = pp_ld_u32(s0);
        u32 fl = (id == 0 || id == 1 || id == 2 || id == 9 || id == 10) ? 0x42000u : 0;
        u32 h = CI(0x8008E26Cu, "iiii", "func_8008E26C", 4, A(s), A(s1), A(0xFFFFFFFFu), A(fl));
        pp_st_u32(s0 + 4, h);
        pp_st_u32(0x8012E73Cu + 0x44u * h, pp_ld_u32(fp + 0x6C));
        CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(h), A(1), A(15));
        CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(s0 + 4)), A(0), A(m));
    }
    pp_st_u32(fp + 0x10, 1);
    u32 v = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x80120254u), A(fp + 0x66), A(0), A(lang()), A(1));
    s0 = BOARD(p);
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0x346)), A(v), A(0xFFFFFFFFu));
    u32 s1 = s0 + 0x34C;
    CV(0x8008D6B0u, "ii", "math_utility", 2, A(ORIGIN), A(s1));
    f32 f24 = pp_ld_f32(0x801241FCu);
    CV(0x800B5898u, "fi", "func_800B5898", 2, AF(f24), A(s1));
    pp_st_f32(s0 + 0x370, 0.0f);
    if (pp_ld_s16(NPL) >= 2) pp_st_f32(s0 + 0x374, 105.0f);
    else pp_st_f32(s0 + 0x374, 115.0f);
    f32 f20 = 1.0f;
    f32 a = pp_ld_f32(s0 + 0x370) * f20, b = pp_ld_f32(s0 + 0x374) * f20;
    pp_st_f32(s0 + 0x370, a);
    pp_st_f32(s0 + 0x374, b);
    pp_st_f32(s0 + 0x378, 200.0f * f20);
    pp_st_u32(fp + 0x10, 1);
    v = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x80120264u), A(fp + 0x66), A(0), A(lang()), A(1));
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0x386)), A(v), A(0xFFFFFFFFu));
    pp_st_u32(fp + 0x10, 1);
    v = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x8012026Cu), A(fp + 0x66), A(0), A(lang()), A(1));
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0x3C6)), A(v), A(0xFFFFFFFFu));
    s1 = s0 + 0x3CC;
    CV(0x8008D6B0u, "ii", "math_utility", 2, A(ORIGIN), A(s1));
    CV(0x800B5898u, "fi", "func_800B5898", 2, AF(f24), A(s1));
    pp_st_f32(s0 + 0x3F0, pp_ld_f32(0x80124200u));
    if (pp_ld_s16(NPL) >= 2) pp_st_f32(s0 + 0x3F4, pp_ld_f32(0x80124204u));
    else pp_st_f32(s0 + 0x3F4, pp_ld_f32(0x80124208u));
    a = pp_ld_f32(s0 + 0x3F0) * f20;
    b = pp_ld_f32(s0 + 0x3F4) * f20;
    f32 f22 = 100.0f * f20;
    pp_st_f32(s0 + 0x3F0, a);
    pp_st_f32(s0 + 0x3F4, b);
    pp_st_f32(s0 + 0x3F8, f22);
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(s1), A(s1), AF(fbits(0x3F000000u)));
    s1 = s0 + 0x40C;
    CV(0x8008D6B0u, "ii", "math_utility", 2, A(ORIGIN), A(s1));
    CV(0x800B5898u, "fi", "func_800B5898", 2, AF(f24), A(s1));
    pp_st_f32(s0 + 0x430, pp_ld_f32(0x8012420Cu));
    if (pp_ld_s16(NPL) >= 2) pp_st_f32(s0 + 0x434, pp_ld_f32(0x80124210u));
    else pp_st_f32(s0 + 0x434, pp_ld_f32(0x80124214u));
    s32 q = p;
    a = pp_ld_f32(s0 + 0x430) * f20;
    b = pp_ld_f32(s0 + 0x434) * f20;
    pp_st_f32(s0 + 0x438, f22);
    pp_st_f32(s0 + 0x430, a);
    pp_st_f32(s0 + 0x434, b);
    pp_st_u32(0x80154618u + 4u * (u32)q, 1);
    pp_st_u32(0x80154630u + 4u * (u32)q, 1);
    CV(0x800B82C8u, "", "particle_velocity_set", 0);
}

/* 0x800D7D40: release the 17 column objects of player s4, board not built */
void fe_mainui_clear(u32 s4)
{
    PP_FRAME_ROM(fp, 0x18);
    pp_st_u32(fp + 0x18, s4);
    s32 p = (s8)s4;
    u32 r = BOARD(p);
    for (u32 k = 0; k != 0x440; k += 0x40, r += 0x40) {
        s32 h = pp_ld_s32(r + 4);
        if (h == -1) continue;
        CV(0x80090088u, "iii", "entity_spawn_callback", 3, A((u32)(s32)(s16)h), A(0), A(0));
        pp_st_s32(r + 4, -1);
    }
    pp_st_u32(0x80154618u + 4u * (u32)p, 0);
}

/* 0x800D7DC4: close every board, stop the board sound, set up = 0 */
void fe_mainui_close(void)
{
    PP_FRAME_ROM(fp, 0x40);
    (void)fp;
    for (s32 i = 0; i != 4; i++) {
        pp_st_u8(ACT + (u32)i, 0);
        pp_st_u8(SHOWN + (u32)i, 0);
        CV(0x800D7D40u, "i", "fe_mainui_clear", 1, A((u32)(s32)(s8)i));
    }
    u32 h = pp_ld_u32(SND);
    if (h != 0) {
        CV(0x800B358Cu, "i", "sound_stop", 1, A(h));
        pp_st_u32(SND, 0);
    }
    pp_st_u8(SETUP, 0);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_frame(const PPArg *a) { RET0; (void)a; fe_mainui_frame(); return r; }
static PPRet t_board(const PPArg *a) { RET0; fe_mainui_board(a[0].v.i); return r; }
static PPRet t_setup(const PPArg *a) { RET0; fe_mainui_setup(a[0].v.i); return r; }
static PPRet t_clear(const PPArg *a) { RET0; fe_mainui_clear(a[0].v.i); return r; }
static PPRet t_close(const PPArg *a) { RET0; (void)a; fe_mainui_close(); return r; }
static const PPPortInfo mu_800D91A0 = { "fe_mainui_frame", 0x800D91A0u, "", 'v', 32, t_frame, 'h' };
static const PPPortInfo mu_800D816C = { "fe_mainui_board", 0x800D816Cu, "i", 'v', 32, t_board, 'h' };
static const PPPortInfo mu_800D8C58 = { "fe_mainui_setup", 0x800D8C58u, "i", 'v', 32, t_setup, 'h' };
static const PPPortInfo mu_800D7D40 = { "fe_mainui_clear", 0x800D7D40u, "i", 'v', 32, t_clear, 'h' };
static const PPPortInfo mu_800D7DC4 = { "fe_mainui_close", 0x800D7DC4u, "", 'v', 32, t_close, 'h' };
const PPPortInfo *const fe10_mainui_entries[] = { &mu_800D91A0, &mu_800D816C, &mu_800D8C58, &mu_800D7D40, &mu_800D7DC4, NULL };
