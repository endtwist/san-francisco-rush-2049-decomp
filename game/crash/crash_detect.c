/*
 * crash_detect — per-car crash detection, run after the physics step.
 *
 * Called once per car; slot = s16 car+0x7C6, rec = player record 0x80152818 + slot * 0x3B8.
 * Does nothing while s8 rec+0x359 is set (car finished or out). Then:
 * 1. Wheel load levels: each wheel's value at car+0x5DC + 4w is compared with three
 *    tuning floats (0x80124394, 0x80124398, 0x8012439C); s8 car+0x642 = highest level
 *    reached (0..3), s16 car+0x644 = mask of wheels that raised it.
 * 2. Body impact: the body speed |car+0x10| is reduced when 3 or 4 of the corner
 *    vectors (car+0x64, +0x70, +0x7C, +0x88) are long (tuning floats at 0x801243A0..0x801243A8).
 * 3. Outside game mode 6 it sets the crash byte car+0x640 = 1 when that speed
 *    exceeds the limit at car+0x63C, the forward speed car+0x3F0 exceeds 400, or the
 *    spin rate car+0x50 is beyond +/-10. A human car (car+0x7CC == 2) is exempt while
 *    s8 0x80142B00 is set.
 * 4. Roof: car+0x641 = 0; when one of four corner heights (car+0xE0, +0xEC, +0xC8,
 *    +0xD4) is below -700, a roof score of 1..3 is built from car+0x5EC..0x5F8 and, for
 *    slow, near-stationary or upside-down cars (thresholds 5, 40, 100 with the tuning
 *    floats 0x801243AC and 0x801243B0), the car crashes and car+0x641 may be set.
 *    In game modes 4 and 6 a first crash also calls the overlay function 0x803914B4.
 *
 * ROM: 0x800E0B20 (1580 bytes)
 */
#include "crash/crash.h"

#define G_MODE   0x8014A110u
#define G_PREC   0x80152818u
#define G_HUMAN_NOCRASH 0x80142B00u   /* s8: a human car does not crash on impacts while != 0 */

static f32 vmag(u32 v) { return pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(v)); }

/* the ROM's crash statement block (0x800E0FC8.. / 0x800E1054.. / 0x800E10F0..):
 * the caller has checked car+0x640 == 0 */
static void crash_set(u32 car)
{
    s32 slot = pp_ld_s16(car + 0x7C6);
    s32 mode = pp_ld_s32(G_MODE);
    s32 s8slot = (s8)slot;
    if (mode == 6 || mode == 4)
        pp_call_v(0x803914B4u, "iii", "overlay_803914B4", 3, pp_ai((u32)s8slot), pp_ai((u32)s8slot), pp_ai((u32)-1));
    pp_st_s8(car + 0x640, 1);
}

void crash_detect(u32 car)
{
    s32 slot = pp_ld_s16(car + 0x7C6);
    u32 rec = G_PREC + (u32)slot * 0x3B8u;
    if (pp_ld_s8(rec + 0x359) != 0) return;

    /* 1. wheel load levels */
    f32 k1 = pp_ld_f32(0x80124394u), k2 = pp_ld_f32(0x80124398u), k3 = pp_ld_f32(0x8012439Cu);
    s32 level = 0, mask = 0;
    for (s32 w = 0; w < 4; w++) {
        f32 f = pp_ld_f32(car + 0x5DC + (u32)w * 4u);
        if (k3 < f && level < 3) { mask = (s16)(mask | (1 << w)); level = 3; }
        else if (k2 < f && level < 2) { mask = (s16)(mask | (1 << w)); level = 2; }
        else if (k1 < f && level <= 0) { mask = (s16)(mask | (1 << w)); level = 1; }
    }
    pp_st_s16(car + 0x644, (s16)mask);
    pp_st_s8(car + 0x642, (s8)level);

    /* 2. body impact */
    f32 m = vmag(car + 0x10);
    f32 lim = pp_ld_f32(car + 0x63C);
    if (lim < m) {
        f32 cl = lim * pp_ld_f32(0x801243A0u);
        f32 s = 0.0f; s32 n = 0;
        f32 v = vmag(car + 0x64);
        if (cl < v) { s = 0.0f + v; n = 1; }
        v = vmag(car + 0x70);
        if (cl < v) { s = s + v; n++; }
        v = vmag(car + 0x7C);
        if (cl < v) { s = s + v; n++; }
        v = vmag(car + 0x88);
        if (cl < v) { s = s + v; n++; }
        if (n >= 4) m = m - s * pp_ld_f32(0x801243A4u);
        else if (n >= 3) m = m - s * pp_ld_f32(0x801243A8u);
    }

    /* 3. impact / overspeed / spin (not in battle) */
    s32 mode = pp_ld_s32(G_MODE);
    int hit = 0;
    if (mode != 6) {
        if (pp_ld_f32(car + 0x63C) < m) hit = 1;
        else if (400.0f < pp_ld_f32(car + 0x3F0)) hit = 1;
        else {
            f32 r = pp_ld_f32(car + 0x50);
            if (10.0f < r || r < -10.0f) hit = 1;
        }
    }
    if (hit && pp_ld_s8(car + 0x640) == 0 && !(pp_ld_s8(car + 0x7CC) == 2 && pp_ld_s8(G_HUMAN_NOCRASH) != 0))
        pp_st_s8(car + 0x640, 1);

    /* 4. roof */
    f32 roof = 0.0f;
    pp_st_s8(car + 0x641, 0);
    if (pp_ld_f32(car + 0xE0) < -700.0f || pp_ld_f32(car + 0xEC) < -700.0f || pp_ld_f32(car + 0xC8) < -700.0f
        || pp_ld_f32(car + 0xD4) < -700.0f) {
        f32 c;
        roof = 1.0f;
        c = pp_ld_f32(car + 0x5F0);
        if (3.0f < c && c < 5.0f) {
            c = pp_ld_f32(car + 0x5F4);
            if (3.0f < c && c < 5.0f) roof = 1.0f + 1.0f;
        }
        c = pp_ld_f32(car + 0x5EC);
        if (3.0f < c && c < 5.0f) {
            c = pp_ld_f32(car + 0x5F8);
            if (3.0f < c && c < 5.0f) roof = roof + 1.0f;
        }
    }
    if (0.0f < roof && pp_ld_f32(car + 0x2FC) < pp_ld_f32(0x801243ACu) && pp_ld_f32(car + 0x3F0) < 5.0f) {
        if (pp_ld_s8(car + 0x640) != 0) return;
        crash_set(car);
        return;
    }
    if (2.0f <= roof && pp_ld_f32(car + 0x3F0) < 40.0f) {
        if (pp_ld_s8(car + 0x640) != 0) return;
        crash_set(car);
        return;
    }
    if (!(2.0f <= roof)) return;
    if (!(pp_ld_f32(car + 0x2FC) < pp_ld_f32(0x801243B0u))) return;
    if (pp_ld_f32(car + 0x3F0) < 100.0f && pp_ld_s8(car + 0x640) == 0) crash_set(car);
    pp_st_s8(car + 0x641, 1);
}
