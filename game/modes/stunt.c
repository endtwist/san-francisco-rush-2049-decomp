/*
 * stunt — stunt trick scoring and two trick detectors, on the RDRAM mirror.
 *
 * stunt_award (ROM 0x800C1B60) records one trick of the given type for a player in
 * the 0x78-byte stunt record at 0x80152038 + player * 0x78: it counts the types in the
 * current combo, raises the multiplier for each new type after the first, and adds the
 * trick's points (5 for types 0 to 4, 7, 8 and 9, 3 for types 5 and 6, 0 for type 11).
 * Type 11 (land) closes the combo: it adds the PERFECT bonus (a flip or roll or spin
 * done alone, or with air time, and with at most 1.0 of wing measure) or the wing
 * bonus (no wings: +7, partial wings up to 3: +2) and the combo bonus by number of
 * different types (3 to 10 types: +10, 20, 40, 60, 80, 100, 500, 1000), multiplies the
 * points by the multiplier when it is at least 2, adds them to the total, updates the best
 * stunt, moves the combo to the "last" fields and clears the player's trick detector slice.
 * Trick types are the enum in stunt.h: 0 back flip, 1 front flip, 2 left roll, 3 right
 * roll, 4 spin, 5 twist, 6 two-wheel, 7 wheelie, 8 endo, 9 air time, 11 land.
 * stunt_detect_wheelie (0x800C2004) and stunt_detect_endo (0x800C220C) watch the car's
 * wheel load measures: a wheelie starts when the rear wheels are heavily loaded and the
 * front ones light, an endo mirrors that, and each pays one award per 0.15 s after
 * the first 0.25 s once it ends (or the car lands).
 *
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 * ROM: 0x800C2004 (520 bytes)  stunt_detect_wheelie
 * ROM: 0x800C220C (524 bytes)  stunt_detect_endo
 */
#include "stunt.h"
void pp_stunt_detect_wheelie(s32 idx);
void pp_stunt_detect_endo(s32 idx);

s32 g_stunt_stale_points = 0;

/* trick points: jump table 0x80123E94 (12 entries) */
static s32 stunt_type_points(s32 type, int* stale)
{
    *stale = 0;
    switch (type) {
    case 0: case 1: case 2: case 3: case 4: case 7: case 8: case 9: return 5;
    case 5: case 6: return 3;
    case 11: return 0;
    default: *stale = 1; return g_stunt_stale_points; /* 10, >=12 */
    }
}

void stunt_award(s32 player, s32 type)
{
    const u32 r = STUNT_REC_ADDR(player);
    s32 pts, a1, i, stale;

    gc_w32(r + SR_LANDED, 0);
    gc_w16(r + SR_ACTIVE, 1);
    gc_wf32(r + SR_LAST_TIME, gc_rf32(STUNT_CLOCK_ADDR));

    if (type != STUNT_LAND) {
        u32 c = r + SR_CNT + (u32)type * 2u;
        if (gc_rs16(c) == 0 && gc_rs32(r + SR_SEQ) > 0) {
            gc_w32(r + SR_MULT, (u32)(gc_rs32(r + SR_MULT) + 1));
            gc_w32(r + SR_NEW_TYPES, (u32)(gc_rs32(r + SR_NEW_TYPES) + 1));
        }
        gc_w16(c, (u16)(gc_rs16(c) + 1));
    }
    if (type != gc_rs32(r + SR_LAST_TYPE)) {
        gc_w32(r + SR_LAST_TYPE, (u32)type);
        gc_w32(r + SR_SEQ, (u32)(gc_rs32(r + SR_SEQ) + 1));
    }
    pts = stunt_type_points(type, &stale);
    if (stale) GC_STUB("stunt_award: type 10/>=12 reads an uninitialised ROM stack word");
    if (type == STUNT_LAND) gc_w32(r + SR_LANDED, 1);
    gc_w32(r + SR_CUR, (u32)(gc_rs32(r + SR_CUR) + pts));
    gc_w32(r + SR_MULT_SHOWN, (u32)gc_rs32(r + SR_MULT));
    if (type != STUNT_LAND) return;

    if (gc_rs16(r + SR_NO_BONUS) == 0) {
        s16 cnt[10];
        s32 mult, cur;
        a1 = 0;
        for (i = 0; i < 10; i++) {
            cnt[i] = gc_rs16(r + SR_CNT + 2u * i);
            if (cnt[i] > 0) a1++;
            gc_w16(r + SR_CUM + 2u * i, (u16)(gc_rs16(r + SR_CUM + 2u * i) + cnt[i]));
        }
        mult = gc_rs32(r + SR_MULT);
        {
            const f32 wing = gc_rf32(r + SR_WING);
            const int flip_roll_spin = cnt[0] || cnt[1] || cnt[2] || cnt[3] || cnt[4];
            if (flip_roll_spin && wing <= 1.0f &&
                (a1 == 1 || (a1 == 2 && cnt[STUNT_AIR_TIME] != 0))) {
                /* PERFECT bonuses */
                if (cnt[STUNT_SPIN] != 0) { gc_w8(r + SR_MSG, 11); mult += 15; }
                else if (cnt[0] != 0 || cnt[1] != 0) { gc_w8(r + SR_MSG, 13); mult += 25; }
                else { gc_w8(r + SR_MSG, 12); mult += 25; }
            } else if (cnt[STUNT_AIR_TIME] || cnt[STUNT_TWIST] || flip_roll_spin) {
                /* wing bonuses */
                if (wing == 0.0f) { gc_w8(r + SR_WING_MSG, 1); mult += 7; }
                else if (wing <= 3.0f) { gc_w8(r + SR_WING_MSG, 2); mult += 2; }
            }
        }
        if (a1 >= 3) {
            /* combo bonuses: jump table 0x80123EC4 */
            static const s32 combo[8] = { 10, 20, 40, 60, 80, 100, 500, 1000 };
            gc_w8(r + SR_MSG, (u8)a1);
            if ((u32)(a1 - 3) < 8u) mult += combo[a1 - 3];
        }
        gc_w32(r + SR_MULT, (u32)mult);
        cur = gc_rs32(r + SR_CUR);
        if (mult >= 2) {
            cur = (s32)((u32)cur * (u32)mult);   /* multu, low word */
            gc_w32(r + SR_CUR, (u32)cur);
        }
        gc_w32(r + SR_TOTAL, (u32)(gc_rs32(r + SR_TOTAL) + cur));
        if (gc_rs32(r + SR_BEST) < cur) gc_w32(r + SR_BEST, (u32)cur);
    }

    /* commit / reset (0x800C1F24) */
    gc_w8(r + SR_MSG_PREV, gc_r8(r + SR_MSG));
    gc_w32(r + SR_LAST_SCORE, gc_r32(r + SR_CUR));
    gc_w8(r + SR_WING_MSG_PREV, gc_r8(r + SR_WING_MSG));
    for (i = 0; i < 10; i++) {
        gc_w16(r + SR_PREV + 2u * i, gc_r16(r + SR_CNT + 2u * i));
        gc_w16(r + SR_CNT + 2u * i, 0);
    }
    gc_w8(r + SR_MSG, 0);
    gc_w8(r + SR_WING_MSG, 0);
    gc_w32(r + SR_MULT, 1);
    gc_w32(r + SR_NEW_TYPES, 0);
    gc_w32(r + SR_SEQ, 0);
    gc_w32(r + SR_CUR, 0);
    gc_wf32(r + SR_WING, 0.0f);
    {
        const u32 d = STUNT_DET_BASE + (u32)player * STUNT_DET_STRIDE;
        for (i = 0; i < (s32)STUNT_DET_STRIDE; i++) gc_w8(d + (u32)i, 0); /* 0x80002790(d,0,0x7C) */
        gc_w32(d, gc_r32(d) | 0x15000000u);
    }
}

/* Award loop shared by both detectors: after the trick ends, (end - start)
 * beyond 0.25 s pays one award per 0.15 s (rodata 0x80123EE4 / 0x80123EE8 =
 * 0x3E19999A, read from RDRAM). */
static void stunt_timed_awards(s32 player, s32 type, u32 t_start, u32 t_end)
{
    f32 t;
    gc_wf32(t_end, gc_rf32(STUNT_CLOCK_ADDR));
    t = gc_rf32(t_end) - gc_rf32(t_start);
    if (!(0.25f < t)) return;
    t = t - 0.25f;
    if (!(0.0f < t)) return;
    do {
        stunt_award(player, type);
        t = t - 0.15f;
    } while (0.0f < t);
}

void pp_stunt_detect_wheelie(s32 player)
{
    const u32 d = STUNT_DET_BASE + (u32)player * STUNT_DET_STRIDE;
    const u32 car = STUNT_CAR_BASE + (u32)player * STUNT_CAR_STRIDE;
    const u32 flags = gc_r32(d);
    if (flags & 4u) {
        if (gc_rs32(STUNT_G_MODE_ADDR) < 3 && gc_rs32(STUNT_G_F730_ADDR) <= 0 &&
            !(0.75f < gc_rf32(car + 0x5F4)) && !(0.75f < gc_rf32(car + 0x5F8)) &&
            !(gc_rf32(car + 0x5EC) < 1.0f) && !(gc_rf32(car + 0x5F0) < 1.0f))
            return;                                  /* wheelie continues */
        gc_w32(d, flags & ~4u);
        stunt_timed_awards(player, STUNT_WHEELIE, d + 0x4C, d + 0x50);
        return;
    }
    if (!(gc_rs32(STUNT_G_MODE_ADDR) == 2 && gc_rs32(STUNT_G_F728_ADDR) == 2)) {
        if (!(gc_rf32(car + 0x5F4) < 0.75f) && !(gc_rf32(car + 0x5F8) < 0.75f)) return;
        if (!(2.5f < gc_rf32(car + 0x5EC))) return;
        if (!(2.5f < gc_rf32(car + 0x5F0))) return;
    }
    gc_w32(d, flags | 4u);
    gc_wf32(d + 0x4C, gc_rf32(STUNT_CLOCK_ADDR));
    gc_wf32(d + 0x50, -1.0f);
}

void pp_stunt_detect_endo(s32 player)
{
    const u32 d = STUNT_DET_BASE + (u32)player * STUNT_DET_STRIDE;
    const u32 car = STUNT_CAR_BASE + (u32)player * STUNT_CAR_STRIDE;
    const u32 flags = gc_r32(d);
    if (flags & 2u) {
        if (gc_rs32(STUNT_G_MODE_ADDR) < 3 && gc_rs32(STUNT_G_F728_ADDR) <= 0 &&
            !(0.75f < gc_rf32(car + 0x5EC)) && !(0.75f < gc_rf32(car + 0x5F0)) &&
            !(gc_rf32(car + 0x5F4) < 1.0f) && !(gc_rf32(car + 0x5F8) < 1.0f))
            return;                                  /* endo continues */
        gc_w32(d, flags & ~2u);
        stunt_timed_awards(player, STUNT_ENDO, d + 0x44, d + 0x48);
        return;
    }
    if (!(gc_rs32(STUNT_G_MODE_ADDR) == 2 && gc_rs32(STUNT_G_F730_ADDR) == 2)) {
        const int lowA = gc_rf32(car + 0x5EC) < 0.75f || gc_rf32(car + 0x5F0) < 0.75f;
        /* ROM short-circuit shape: ((lowA) && 5F4 > 2.5) || 5F8 > 2.5 */
        if (!((lowA && 2.5f < gc_rf32(car + 0x5F4)) || 2.5f < gc_rf32(car + 0x5F8))) return;
    }
    gc_w32(d, flags | 2u);
    gc_wf32(d + 0x44, gc_rf32(STUNT_CLOCK_ADDR));
    gc_wf32(d + 0x48, -1.0f);
}
