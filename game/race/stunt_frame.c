/*
 * race_stunt_frame — the stunt-mode per-frame update.
 *
 * Runs in game mode 4, in place of the place display and the checkpoint check. For
 * each local player it counts the wheels touching, the airborne state and the
 * angular rates, runs the trick detectors (roll, spin, flip, endo, wheelie) and the
 * inlined spin, air-time and two-wheel checks, and gives score codes through
 * stunt_award: type 5 (twist) for the inlined spin check, type 6 (two-wheel) per
 * 0.15 s of two-wheel driving after the first 0.25 s, type 9 (air time) per second
 * beyond 5 s, and type 11 (land, which closes the combo) 1 s after landing with a
 * combo open. A wrecked or respawning car has its trick flags reset to 0x15000000. When
 * the race-over flag is set, a landing timer (0x8016139C) restarts whenever a player
 * still has a trick in progress; once none does, at 2.69 s it sets the round-over
 * flag at 0x80152738.
 *
 * ROM: 0x800C2BE0 (2456 bytes)
 */
#include "runtime/pp_rt.h"
#include "race/race.h"
#include <math.h>

#define G_NHUMANS   0x8014A108u
#define G_TRICK     0x801569B8u   /* stride 0x7C */
#define G_PREC      0x80152818u
#define G_CARS      0x8014A250u
#define G_SCORE     0x80152038u   /* stride 0x78 */
#define G_DT        0x8002EB94u
#define G_CLOCK     0x801543CCu
#define G_LANDING   0x8013FECBu
#define G_LTIMER    0x8016139Cu
#define G_ROUNDOVER 0x80152738u
#define G_WHEELS    0x80157238u
#define G_WL        0x8015B248u
#define G_WR        0x8015B258u
#define G_WF        0x8015F730u
#define G_WB        0x8015F728u
#define G_AIRBORNE  0x80161360u
#define G_RATES     0x80161388u
#define G_FLIPX     0x80156BC8u
#define G_FLIPY     0x80156BD8u
#define G_FLIPZ     0x80156CE4u

static void score(s32 i, s32 code)
{
    /* IPA t1 = player, a0 = code, a1 = a scratch register the callee
     * zeroes before reading (registry sig "iii"; the value is never used) */
    pp_call_v(0x800C1B60u, "iii", "stunt_award", 3, pp_ai((u32)i), pp_ai((u32)code), pp_ai(0));
}

static void inc(u32 a) { pp_st_s32(a, pp_ld_s32(a) + 1); }
static void flags_and(u32 p, u32 m) { pp_st_s32(p, (s32)((u32)pp_ld_s32(p) & m)); }
static void flags_or(u32 p, u32 m) { pp_st_s32(p, (s32)((u32)pp_ld_s32(p) | m)); }

/* inlined 0x800C2428: spin (sum of |rates| over the air phase >= pi with
 * at least two axes past 0.4713) */
static void spin(s32 i)
{
    u32 p = G_TRICK + (u32)i * 0x7Cu, c = G_PREC + (u32)i * 0x3B8u;
    if (pp_ld_s32(p) & 0x80) {
        s32 n = 0;
        if (pp_ld_s32(G_WHEELS) >= 3) flags_and(p, ~0x80u);
        else if (pp_ld_s32(G_WHEELS) == 0) {
            pp_st_f32(p + 0x28, pp_ld_f32(p + 0x28) + fabsf(pp_ld_f32(c + 0x368)));
            pp_st_f32(p + 0x2C, pp_ld_f32(p + 0x2C) + fabsf(pp_ld_f32(c + 0x36C)));
            pp_st_f32(p + 0x30, pp_ld_f32(p + 0x30) + fabsf(pp_ld_f32(c + 0x370)));
        }
        if (0.4712389f < pp_ld_f32(p + 0x28)) n = 1;
        if (0.4712389f < pp_ld_f32(p + 0x2C)) n++;
        if (0.4712389f < pp_ld_f32(p + 0x30)) n++;
        if (n >= 2 && 3.1415927f <= pp_ld_f32(p + 0x30) + (pp_ld_f32(p + 0x28) + pp_ld_f32(p + 0x2C))) {
            flags_and(p, ~0x70u);
            score(i, 5);
            pp_st_f32(p + 0x28, 0.0f);
            pp_st_f32(p + 0x2C, 0.0f);
            pp_st_f32(p + 0x30, 0.0f);
        }
    } else if (pp_ld_s32(G_AIRBORNE) != 0) {
        flags_or(p, 0x80u);
        pp_st_f32(p + 0x28, fabsf(pp_ld_f32(c + 0x368)));
        pp_st_f32(p + 0x2C, fabsf(pp_ld_f32(c + 0x36C)));
        pp_st_f32(p + 0x30, fabsf(pp_ld_f32(c + 0x370)));
    }
}

/* inlined 0x800C2420: air time (one score 9 per second beyond 5 s) */
static void air_time(s32 i)
{
    u32 p = G_TRICK + (u32)i * 0x7Cu;
    if (pp_ld_s32(p) & 0x100) {
        if (pp_ld_s32(G_WHEELS) > 0 || (pp_ld_s32(G_PREC + (u32)i * 0x3B8u + 0xE8) & 0x100000)) {
            pp_st_f32(p + 0x38, pp_ld_f32(G_CLOCK));
            f32 r = pp_ld_f32(p + 0x38) - pp_ld_f32(p + 0x34);
            flags_and(p, ~0x100u);
            while (r > 5.0f) {
                score(i, 9);
                r = r - 1.0f;
            }
        }
    } else if (pp_ld_s32(G_WHEELS) == 0) {
        flags_or(p, 0x100u);
        pp_st_f32(p + 0x38, -1.0f);
        pp_st_f32(p + 0x34, pp_ld_f32(G_CLOCK));
    }
}

/* inlined 0x800C2418: two-wheel driving (score 6 per 0.15 s beyond 0.25 s) */
static void two_wheels(s32 i)
{
    u32 p = G_TRICK + (u32)i * 0x7Cu;
    if (pp_ld_s32(p) & 1) {
        if (pp_ld_s32(G_WHEELS) >= 3 || pp_ld_s32(G_WHEELS) < 2) {
            pp_st_f32(p + 0x40, pp_ld_f32(G_CLOCK));
            f32 r = pp_ld_f32(p + 0x40) - pp_ld_f32(p + 0x3C);
            flags_and(p, ~1u);
            if (r > 0.25f) {
                r = r - 0.25f;
                while (r > 0.0f) {
                    score(i, 6);
                    r = r - 0.15f;
                }
            }
        }
    } else if (pp_ld_s32(G_WHEELS) == 2 && (pp_ld_s32(G_WL) == 2 || pp_ld_s32(G_WR) == 2)) {
        flags_or(p, 1u);
        pp_st_f32(p + 0x40, -1.0f);
        pp_st_f32(p + 0x3C, pp_ld_f32(G_CLOCK));
    }
}

/* sign of an angular rate against its pair of flags (bit a: positive
 * phase, bit b: negative phase) */
static void flip(u32 p, f32 rate, u32 a, u32 b, u32 out)
{
    if ((pp_ld_s32(p) & a) && rate < 0.0f) {
        flags_and(p, ~a);
        flags_or(p, b);
        pp_st_s32(out, 1);
    } else if (pp_ld_s32(p) & b) {
        if (rate >= 0.0f) {
            flags_and(p, ~b);
            flags_or(p, a);
            pp_st_s32(out, 1);
        }
    }
}

static void wheel(u32 h, u32 off, u32 side, u32 end)
{
    if (pp_ld_u16(h + off) != 8) { inc(G_WHEELS); inc(side); inc(end); }
}

/* 0x800C2BE0 */
void race_stunt_frame(void)
{
    /* the ROM frame is 0x70 bytes: the score callee 0x800C1B60 reads an
     * uninitialised local (its sp+24, data/romslots.txt), i.e. whatever the
     * previous callee left below this frame; a shadow frame of the same size
     * puts the ROM callees' frames at the same addresses, so the C sees the
     * same stale word. */
    PP_FRAME_ROM(fp, 0x70);                                                 /* frame */
    (void)fp;
    s32 i;
    if (pp_ld_s8(G_LANDING) != 0) {
        s32 ok = 1;
        for (i = 0; i < pp_ld_s16(G_NHUMANS); i++) {
            if (pp_ld_s32(G_TRICK + (u32)i * 0x7Cu) & 0x1F7) {
                pp_st_f32(G_LTIMER, 0.0f);
                ok = 0;
            }
        }
        if (ok) {
            pp_st_f32(G_LTIMER, pp_ld_f32(G_LTIMER) + pp_ld_f32(G_DT));
            if (2.69f <= pp_ld_f32(G_LTIMER)) pp_st_s32(G_ROUNDOVER, 1);
        }
    }
    for (i = 0; i < pp_ld_s16(G_NHUMANS); i++) {
        u32 p = G_TRICK + (u32)i * 0x7Cu, c = G_PREC + (u32)i * 0x3B8u, h = G_CARS + (u32)i * 0x808u;
        u32 s = G_SCORE + (u32)i * 0x78u;
        if ((pp_ld_s32(p) & 0x1F0) && pp_ld_s16(h + 0x3F8) != 0)
            pp_st_f32(s + 0x60, pp_ld_f32(s + 0x60) + pp_ld_f32(G_DT));
        if (((u32)pp_ld_s32(p) & 0xC08FFFFFu) && (pp_ld_s8(c + 0x358) != 0 || pp_ld_s16(h + 0x6C4) != -1)) {
            pp_st_s32(p, 0x15000000);
            continue;
        }
        pp_st_s32(G_WB, 0); pp_st_s32(G_WF, 0); pp_st_s32(G_WR, 0); pp_st_s32(G_WL, 0); pp_st_s32(G_WHEELS, 0);
        wheel(h, 0x61C, G_WL, G_WF);
        wheel(h, 0x61E, G_WR, G_WF);
        wheel(h, 0x620, G_WL, G_WB);
        wheel(h, 0x622, G_WR, G_WB);
        pp_st_s32(G_AIRBORNE, pp_ld_s32(G_WHEELS) < 3 && pp_ld_s8(c + 0x358) == 0 && pp_ld_s16(h + 0x6C4) == -1);
        pp_st_f32(G_RATES, fabsf(pp_ld_f32(c + 0x368)));
        pp_st_f32(G_RATES + 4, fabsf(pp_ld_f32(c + 0x36C)));
        pp_st_f32(G_RATES + 8, fabsf(pp_ld_f32(c + 0x370)));
        pp_st_s32(G_FLIPZ, 0); pp_st_s32(G_FLIPY, 0); pp_st_s32(G_FLIPX, 0);
        flip(p, pp_ld_f32(c + 0x368), 0x01000000u, 0x02000000u, G_FLIPX);
        flip(p, pp_ld_f32(c + 0x36C), 0x04000000u, 0x08000000u, G_FLIPY);
        flip(p, pp_ld_f32(c + 0x370), 0x10000000u, 0x20000000u, G_FLIPZ);
        pp_call_v(0x800C2944u, "i", "stunt_detect_roll", 1, pp_ai((u32)i));
        pp_call_v(0x800C26C4u, "i", "stunt_detect_spin", 1, pp_ai((u32)i));
        pp_call_v(0x800C2430u, "i", "stunt_detect_flip", 1, pp_ai((u32)i));
        spin(i);
        air_time(i);
        two_wheels(i);
        pp_call_v(0x800C220Cu, "i", "stunt_detect_endo", 1, pp_ai((u32)i));
        pp_call_v(0x800C2004u, "i", "stunt_detect_wheelie", 1, pp_ai((u32)i));
        if (pp_ld_s32(p) & 0x1F7) {
            pp_st_f32(p + 0x54, -1.0f);
        } else if (pp_ld_s32(G_WHEELS) >= 3) {
            if (pp_ld_s32(s + 0x18) == 0) pp_st_f32(s + 0x60, 0.0f);
            if (pp_ld_f32(p + 0x54) == -1.0f && pp_ld_s32(s + 0x18) != 0) pp_st_f32(p + 0x54, pp_ld_f32(G_CLOCK));
        }
        if (pp_ld_s32(G_WHEELS) >= 3 && pp_ld_s32(s + 0x18) != 0) {
            if (pp_ld_f32(p + 0x38) != -1.0f && pp_ld_f32(G_CLOCK) - pp_ld_f32(p + 0x38) > 1.0f) {
                pp_st_f32(p + 0x38, -1.0f);
                score(i, 11);
            }
        }
        flags_and(c + 0xE8, 0xFFEFFFFFu);
    }
}
