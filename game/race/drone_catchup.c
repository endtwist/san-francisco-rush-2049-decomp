/*
 * race_drone_catchup — drone catch-up ("rubber band") update.
 *
 * Sets each drone's speed scale (car+0x7EC) and time boost (car+0x7F0) from its
 * race place. It draws nothing; older notes call it the place display, which is
 * wrong. In attract mode every scale is 1.0. Before 5 s of race clock, drone k of
 * n gets boost 0.98 + 0.02 * (n - 1 - k). After that, humans closer than 70 to
 * each other count as paired, unpaired humans claim the nearest free drone, and
 * scale and boost move towards their targets by at most 0.01 a frame. When the
 * race is over the boost goes to its minimum. Entries the ROM never writes are
 * read as whatever the stack holds, as in the ROM.
 *
 * ROM: 0x800F93A0 (5652 bytes)
 */
#include "runtime/pp_rt.h"
#include "race/race.h"

#define G_NCARS     0x80152744u
#define G_CARS      0x8014A250u
#define G_PREC      0x80152818u
#define G_STATE     0x801174B4u
#define G_CLOCK     0x801543CCu
#define G_DIFF      0x80152030u
#define G_MODE      0x8014A110u
#define G_HCOL      0x8014978Cu
#define G_HHIGH     0x80152570u
#define G_HANDICAP  0x80154484u   /* s16 rows of 0x4C bytes per slot */
#define G_OVER_A    0x8013FECBu
#define G_OVER_B    0x80152718u
#define G_LASTHUMAN 0x80152015u

#define CAR(i)  (G_CARS + (u32)((s32)(i) * 0x808))
#define REC(i)  (G_PREC + (u32)((s32)(i) * 0x3B8))

static u32 F;                         /* frame base (ROM sp) */
#define PLACE(i)  (F + 0x178u + (u32)((s32)(i) * 2))
#define ORDER(i)  (F + 0x188u + (u32)((s32)(i) * 2))
#define PAIRS(i)  (F + 0x194u + (u32)((s32)(i) * 2))
#define DRONE(i)  (F + 0x1A0u + (u32)((s32)(i) * 2))
#define HUMAN(i)  (F + 0x1ACu + (u32)((s32)(i) * 2))
#define DELTA(k)  (F + 0x154u + (u32)((s32)(k) * 4))
#define DIST(a, b) (F + 0xBCu + (u32)((s32)(a) * 24) + (u32)((s32)(b) * 4))

static f32 lerp(f32 in1, f32 in2, f32 x, f32 out1, f32 out2)
{
    return pp_call_f(0x800F92C8u, "fffff", "map_range_clamped", 5, pp_af(in1), pp_af(in2), pp_af(x), pp_af(out1), pp_af(out2));
}

static f32 dist_of(s16 a, s16 b)
{
    return pp_ld_f32(REC(a) + 0x100) - pp_ld_f32(REC(b) + 0x100);
}

static f32 approach(f32 cur, f32 target)
{
    if (cur > target) {
        cur = cur - 0.01f;
        if (cur < target) cur = target;
    } else {
        cur = cur + 0.01f;
        if (cur > target) cur = target;
    }
    return cur;
}

static void steer(s16 index, s32 n, s16 nhum)
{
    s16 index2 = pp_ld_s16(CAR(index) + 0x7E6);
    s16 my_place = pp_ld_s16(PLACE(index));
    f32 place_scale;
    if (pp_ld_s8(G_DIFF) == 5) place_scale = 0.0f;
    else if (my_place == 0) place_scale = 0.5f / (f32)(n - 1);
    else place_scale = (f32)my_place / (f32)(n - 1);
    f32 diff_scale = 1.0f - (f32)pp_ld_s8(G_DIFF) / 5.0f;
    if (pp_ld_s32(G_MODE) == 3) {
        s16 col = pp_ld_s8(G_HCOL);
        s16 high = pp_ld_s8(G_HHIGH) ? 6 : 0;
        s16 slot = pp_ld_s16(CAR(index) + 0x7C6);
        f32 h = (f32)pp_ld_s16(G_HANDICAP + (u32)(slot * 0x4C) + (u32)((col + high) * 2));
        diff_scale = diff_scale * (h * 0.125f + 0.75f);
    }
    f32 max_boost = ((1.0f - 1.1f) * diff_scale + 1.1f)
                    - place_scale * ((0.15f - 0.05f) * diff_scale + 0.05f);
    f32 min_boost = 1.0f - place_scale * ((0.06f - 0.02f) * diff_scale + 0.02f);
    f32 max_brake = 0.9f - place_scale * ((0.6f - 0.1f) * diff_scale + 0.1f);
    f32 min_brake = ((0.96f - 1.0f) * diff_scale + 1.0f)
                    - place_scale * ((0.05f - 0.02f) * diff_scale + 0.02f);
    f32 scale, time_scale, dd, dd2;

    if (index2 != index) {
        dd = dist_of(index, index2);
        if (dd < -20.0f) {
            time_scale = lerp(-300.0f, -60.0f, dd, max_boost, min_boost);
            scale = min_brake;
        } else if (pp_ld_s16(PAIRS(index2)) <= 1) {
            scale = lerp(200.0f, 60.0f, dd, max_brake, min_brake);
            time_scale = min_boost;
        } else {
            scale = min_brake;
            time_scale = min_boost;
        }
    } else if (my_place == 0) {
        index2 = pp_ld_s16(ORDER(1));
        dd = dist_of(index, index2);
        if (dd < 200.0f) {
            time_scale = lerp(200.0f, 0.0f, dd, min_boost, max_boost);
            scale = min_brake;
        } else {
            scale = lerp(500.0f, 200.0f, dd, max_brake, min_brake);
            time_scale = min_boost;
        }
    } else if (my_place == n - 1) {
        index2 = pp_ld_s16(ORDER(n - 2));
        dd = dist_of(index, index2);
        if (dd < -150.0f) {
            time_scale = lerp(-150.0f, -300.0f, dd, min_boost, max_boost);
            scale = min_brake;
        } else {
            scale = lerp(-150.0f, 0.0f, dd, min_brake, max_brake);
            time_scale = min_boost;
        }
    } else {
        index2 = pp_ld_s16(ORDER(my_place - 1));
        dd = dist_of(index, index2);
        index2 = pp_ld_s16(ORDER(my_place + 1));
        dd2 = dist_of(index, index2);
        if (dd > -150.0f && dd2 < 150.0f) {
            f32 target = (dd + dd2) / 2.0f;
            if (target < 0.0f) {
                time_scale = lerp(dd - target, -200.0f, dd, min_boost, max_boost);
                scale = min_brake;
            } else {
                scale = lerp(dd2 - target, 200.0f, dd2, min_brake, max_brake);
                time_scale = min_boost;
            }
        } else {
            s16 ahead = 0, behind = 0, i;
            for (i = 0; i < my_place; i++)
                if (pp_ld_s8(CAR(pp_ld_s16(ORDER(i))) + 0x7CC) == 2) ahead++;
            for (i = my_place; i < n; i++)
                if (pp_ld_s8(CAR(pp_ld_s16(ORDER(i))) + 0x7CC) == 2) behind++;
            if (ahead >= behind) {
                if (dd < -150.0f) {
                    time_scale = lerp(-150.0f, -300.0f, dd, min_boost, max_boost);
                    scale = min_brake;
                } else {
                    scale = lerp(-150.0f, 0.0f, dd, min_brake, max_brake);
                    time_scale = min_boost;
                }
            } else if (dd2 < 150.0f) {
                time_scale = lerp(150.0f, 0.0f, dd2, min_boost, max_boost);
                scale = min_brake;
            } else {
                scale = lerp(500.0f, 150.0f, dd2, max_brake, min_brake);
                time_scale = min_boost;
            }
        }
    }
    if (pp_ld_s8(G_OVER_A) || pp_ld_s8(G_OVER_B)) time_scale = min_boost;
    if (pp_ld_s8(G_LASTHUMAN) && pp_ld_s8(REC(pp_ld_s16(HUMAN(nhum - 1))) + 0xEE) > pp_ld_s16(PLACE(index))) {
        scale = min_brake;
        time_scale = min_boost;
    }
    pp_st_f32(CAR(index) + 0x7EC, approach(pp_ld_f32(CAR(index) + 0x7EC), scale));
    pp_st_f32(CAR(index) + 0x7F0, approach(pp_ld_f32(CAR(index) + 0x7F0), time_scale));
}

/* 0x800F93A0 */
void race_drone_catchup(void)
{
    PP_FRAME(fp, 0x1D8);                                                  /* frame */
    F = fp;
    s16 i, j, k, index, index2;
    s16 nhum = 0, ndr = 0;

    pp_call_v(0x800DE860u, "", "set_catchup", 0);
    s32 n = pp_ld_s8(G_NCARS);
    for (i = 0; i < n; i++) {
        s16 sl = pp_ld_s16(CAR(i) + 0x7C6);
        pp_st_s16(PLACE(sl), pp_ld_s8(REC(sl) + 0xEE));
    }
    for (i = 0; i < n; i++) {
        index = 0;
        for (j = 0; j < n; j++) {
            index = pp_ld_s16(CAR(j) + 0x7C6);
            if (pp_ld_s16(PLACE(index)) == i) break;
        }
        pp_st_s16(ORDER(i), index);
        if (pp_ld_s8(CAR(index) + 0x7CC) == 2) pp_st_s16(HUMAN(nhum++), index);
        else pp_st_s16(DRONE(ndr++), index);
    }
    for (i = 0; i < ndr; i++) pp_st_s16(REC(pp_ld_s16(DRONE(i))) + 0x356, i);

    if (pp_ld_u32(G_STATE) & 8u) {
        for (i = 0; i < n; i++) {
            index = pp_ld_s16(CAR(i) + 0x7C6);
            if (pp_ld_s8(CAR(index) + 0x7CC) == 1) pp_st_f32(CAR(index) + 0x7EC, 1.0f);
        }
        return;
    }
    if (ndr == 0) return;
    if (pp_ld_f32(G_CLOCK) < 5.0f) {
        for (i = 0; i < ndr; i++) {
            j = (s16)(ndr - i - 1);
            pp_st_f32(CAR(pp_ld_s16(DRONE(i))) + 0x7F0, (f32)j * 0.02f + 0.98f);
            pp_st_f32(CAR(pp_ld_s16(DRONE(i))) + 0x7EC, 1.0f);
        }
        return;
    }
    for (i = 0; i < n; i++) {
        index = pp_ld_s16(CAR(i) + 0x7C6);
        pp_st_s16(PAIRS(index), 0);
        u32 gc = REC(index);
        for (j = i; j < n; j++) {
            index2 = pp_ld_s16(CAR(j) + 0x7C6);
            if (index == index2) {
                pp_st_f32(DIST(index, index2), 100000000.0f);
            } else {
                for (k = 0; k < 3; k++)
                    pp_st_f32(DELTA(k), pp_ld_f32(gc + 8 + (u32)k * 4u) - pp_ld_f32(REC(index2) + 8 + (u32)k * 4u));
                f32 d = pp_ld_f32(DELTA(0)) * pp_ld_f32(DELTA(0)) + pp_ld_f32(DELTA(1)) * pp_ld_f32(DELTA(1))
                        + pp_ld_f32(DELTA(2)) * pp_ld_f32(DELTA(2));
                pp_st_f32(DIST(index2, index), d);
                pp_st_f32(DIST(index, index2), d);
            }
        }
    }
    for (i = 0; i < ndr; i++) pp_st_s16(CAR(pp_ld_s16(DRONE(i))) + 0x7E6, pp_ld_s16(DRONE(i)));
    for (i = 0; i < nhum; i++)
        for (j = (s16)(i + 1); j < nhum; j++)
            if (pp_ld_f32(DIST(pp_ld_s16(HUMAN(i)), pp_ld_s16(HUMAN(j)))) < 4900.0f) {
                u32 a = PAIRS(pp_ld_s16(HUMAN(i)));
                pp_st_s16(a, (s16)(pp_ld_s16(a) + 10));
                u32 b = PAIRS(pp_ld_s16(HUMAN(j)));
                pp_st_s16(b, (s16)(pp_ld_s16(b) + 10));
            }
    for (i = 0; i < nhum; i++) {
        if (!(pp_ld_s16(PAIRS(pp_ld_s16(HUMAN(i)))) < 10)) continue;
        index = pp_ld_s16(HUMAN(i));
        s16 my_place = pp_ld_s16(PLACE(index));
        s16 i2 = -1, i3 = -1;
        if (my_place > 0) {
            j = pp_ld_s16(ORDER(my_place - 1));
            if (pp_ld_s8(CAR(j) + 0x7CC) == 1 && pp_ld_s16(PAIRS(j)) == 0) i2 = j;
        }
        if (my_place < n - 1) {
            j = pp_ld_s16(ORDER(my_place + 1));
            if (pp_ld_s8(CAR(j) + 0x7CC) == 1 && pp_ld_s16(PAIRS(j)) == 0) i3 = j;
        }
        if (i2 != -1 && i3 != -1) {
            if (pp_ld_f32(DIST(i3, index)) < pp_ld_f32(DIST(i2, index))) i2 = i3;
        } else if (i2 == -1) {
            i2 = i3;
        }
        if (i2 != -1) {
            pp_st_s16(PAIRS(index), (s16)(pp_ld_s16(PAIRS(index)) + 1));
            pp_st_s16(PAIRS(i2), (s16)(pp_ld_s16(PAIRS(i2)) + 1));
            pp_st_s16(CAR(i2) + 0x7E6, index);
        }
    }
    for (i = 0; i < n; i++) {
        index = pp_ld_s16(CAR(i) + 0x7C6);
        if (pp_ld_s16(CAR(index) + 0x7CA)) steer(index, n, nhum);
    }
}
