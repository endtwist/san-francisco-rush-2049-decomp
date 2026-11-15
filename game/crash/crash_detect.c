/* gamecore/crash/crash_detect.c — hand decompilation of the crash detection 0x800E0B20
 * (ROM 0x800E0B20..0x800E114B, 1580 bytes; no decomp name), docs/078.
 *
 *   void crash_detect(u32 car)
 *
 * Called by the per-car physics step 0x800E3724 right after the physics pipeline
 * 0x800E2A64. slot = s16 car+0x7C6, rec = 0x80152818 + slot * 0x3B8. Nothing happens
 * while s8 rec+0x359 != 0 (finished / out of the race).
 *
 * 1. Wheel load levels: for each wheel w = 0..3, f = car+0x5DC + 4w against the three
 *    tuning floats K3 = [0x8012439C] > K2 = [0x80124398] > K1 = [0x80124394]:
 *    K3 < f and level < 3 -> level 3; else K2 < f and level < 2 -> level 2; else
 *    K1 < f and level <= 0 -> level 1; the wheel's bit (1 << w) is set in the mask
 *    whenever the level is raised. s16 car+0x644 = mask, s8 car+0x642 = level.
 * 2. Body impact: m = |car+0x10| (0x8008B3C8). When car+0x63C < m: the corner
 *    vectors car+0x64 / +0x70 / +0x7C / +0x88 whose |v| exceeds car+0x63C *
 *    [0x801243A0] are counted and summed (s); 4 such corners: m -= s * [0x801243A4],
 *    3: m -= s * [0x801243A8].
 * 3. Crash byte car+0x640 = 1 (unless already set; a human car (s8 car+0x7CC == 2)
 *    only while s8 0x80142B00 == 0) when, outside game mode 6 (s32 0x8014A110):
 *    car+0x63C < m, or the speed car+0x3F0 > 400, or car+0x50 > 10 or < -10.
 * 4. Roof: car+0x641 = 0. If any of car+0xE0 / +0xEC / +0xC8 / +0xD4 is below -700,
 *    r = 1, +1 when both car+0x5F0 and +0x5F4 are in (3, 5), +1 when both +0x5EC and
 *    +0x5F8 are; else r = 0. Then (each "crash" = if car+0x640 == 0: in game modes 6
 *    and 4 the loaded overlay's 0x803914B4(slot, slot, -1) first, car+0x640 = 1):
 *      r > 0 and car+0x2FC < [0x801243AC] and speed < 5:  crash, return
 *               (car+0x640 already set: return);
 *      r >= 2 and speed < 40:                               crash, return
 *               (already set: return);
 *      r >= 2 and car+0x2FC < [0x801243B0]: speed < 100 -> crash; then (in every
 *               sub-case, also when already set or speed >= 100) car+0x641 = 1.
 * Floats 400, 10, -10, -700, 3, 5, 1, 2, 40, 100 are lui immediates; the tuning
 * values are read from the mirror where the ROM reads them. The slot passed to
 * 0x803914B4 is the s16 slot narrowed to s8 (sll/sra 24), twice. The ROM spills the
 * car pointer into its caller's home slot (entry sp+0) around its calls; not
 * mirrored (docs/067 sec. 2). */
#include "crash/crash.h"

#define G_MODE   0x8014A110u
#define G_PREC   0x80152818u
#define G_HUMAN_NOCRASH 0x80142B00u   /* s8: a human car does not crash on impacts while != 0 */

static f32 vmag(u32 v) { return pp_call_f(0x8008B3C8u, "i", "race_vec_mag", 1, pp_ai(v)); }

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
