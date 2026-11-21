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
 * Native: the cars are cars[] (Car: slot_7C6 the slot, kind the human (2) or drone (1) kind, drone_target the car a drone follows, drone_scale_7EC
 * and time_boost the two outputs) and game_car[] (CarData: place_EE the race place, distance_100 the distance, pos the position, weight_index
 * the drone's rank), the handicap rows gShadowTextureId[slot].skill, the difficulty diff. The tables the original kept in its 0x1D8-byte frame
 * (place, order, pair counts, drone and human lists, the squared distances, the position difference) are the locals of the Frame record; an
 * entry the original never writes reads as zero. The word before the human list, which the original reads when no car is human, is the last drone
 * slot.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef race_drone_catchup
#undef set_catchup
#undef map_range_clamped

void race_drone_catchup(void);
void set_catchup(void);
f32 map_range_clamped(f32 in_bound1, f32 in_bound2, f32 input, f32 out_bound1, f32 out_bound2);

typedef struct Frame {
    s16 place[6];       /* race place of each car, by slot */
    s16 order[6];       /* the slot at each place */
    s16 pairs[6];       /* the pairing count of each slot */
    s16 drone[6];       /* the drone slots, in race order */
    s16 human[6];       /* the human slots, in race order */
    f32 dist[6][6];     /* squared distance between two cars */
    f32 delta[3];       /* position difference of two cars */
} Frame;

#define CAR(i)  NAT_AT(cars, (s32)(i))
#define REC(i)  NAT_AT(game_car, (s32)(i))

static f32 lerp(f32 in1, f32 in2, f32 x, f32 out1, f32 out2)
{
    return map_range_clamped(in1, in2, x, out1, out2);
}

static f32 dist_of(s16 a, s16 b)
{
    return REC(a).distance_100 - REC(b).distance_100;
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

static void steer(Frame *f, s16 index, s32 n, s16 nhum)
{
    s16 index2 = CAR(index).drone_target;
    s16 my_place = NAT_AT(f->place, index);
    f32 place_scale;
    f32 diff_scale;
    f32 max_boost;
    f32 min_boost;
    f32 max_brake;
    f32 min_brake;
    f32 scale, time_scale, dd, dd2;
    s16 last_human;

    if (diff == 5) place_scale = 0.0f;
    else if (my_place == 0) place_scale = 0.5f / (f32)(n - 1);
    else place_scale = (f32)my_place / (f32)(n - 1);
    diff_scale = 1.0f - (f32)diff / 5.0f;
    if (game_mode == 3) {
        s16 col = track_index;
        s16 high = hhigh ? 6 : 0;
        s16 slot = CAR(index).slot_7C6;
        f32 h = (f32)NAT_AT(NAT_AT(gShadowTextureId, slot).skill, col + high);
        diff_scale = diff_scale * (h * 0.125f + 0.75f);
    }
    max_boost = ((1.0f - 1.1f) * diff_scale + 1.1f)
                - place_scale * ((0.15f - 0.05f) * diff_scale + 0.05f);
    min_boost = 1.0f - place_scale * ((0.06f - 0.02f) * diff_scale + 0.02f);
    max_brake = 0.9f - place_scale * ((0.6f - 0.1f) * diff_scale + 0.1f);
    min_brake = ((0.96f - 1.0f) * diff_scale + 1.0f)
                - place_scale * ((0.05f - 0.02f) * diff_scale + 0.02f);

    if (index2 != index) {
        dd = dist_of(index, index2);
        if (dd < -20.0f) {
            time_scale = lerp(-300.0f, -60.0f, dd, max_boost, min_boost);
            scale = min_brake;
        } else if (NAT_AT(f->pairs, index2) <= 1) {
            scale = lerp(200.0f, 60.0f, dd, max_brake, min_brake);
            time_scale = min_boost;
        } else {
            scale = min_brake;
            time_scale = min_boost;
        }
    } else if (my_place == 0) {
        index2 = f->order[1];
        dd = dist_of(index, index2);
        if (dd < 200.0f) {
            time_scale = lerp(200.0f, 0.0f, dd, min_boost, max_boost);
            scale = min_brake;
        } else {
            scale = lerp(500.0f, 200.0f, dd, max_brake, min_brake);
            time_scale = min_boost;
        }
    } else if (my_place == n - 1) {
        index2 = NAT_AT(f->order, n - 2);
        dd = dist_of(index, index2);
        if (dd < -150.0f) {
            time_scale = lerp(-150.0f, -300.0f, dd, min_boost, max_boost);
            scale = min_brake;
        } else {
            scale = lerp(-150.0f, 0.0f, dd, min_brake, max_brake);
            time_scale = min_boost;
        }
    } else {
        index2 = NAT_AT(f->order, my_place - 1);
        dd = dist_of(index, index2);
        index2 = NAT_AT(f->order, my_place + 1);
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
                if (CAR(NAT_AT(f->order, i)).kind == 2) ahead++;
            for (i = my_place; i < n; i++)
                if (CAR(NAT_AT(f->order, i)).kind == 2) behind++;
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
    if (race_over.unk_0_0 || race_over_b) time_scale = min_boost;
    last_human = nhum > 0 ? f->human[nhum - 1] : f->drone[5];
    if (final_lap && REC(last_human).place_EE > f->place[index]) {
        scale = min_brake;
        time_scale = min_boost;
    }
    CAR(index).drone_scale_7EC = approach(CAR(index).drone_scale_7EC, scale);
    CAR(index).time_boost = approach(CAR(index).time_boost, time_scale);
}

/* race_drone_catchup @ 0x800F93A0 */
void race_drone_catchup(void)
{
    Frame frame;
    Frame *f = &frame;
    s16 i, j, k, index, index2;
    s16 nhum = 0, ndr = 0;
    s32 n;

    memset(&frame, 0, sizeof frame);
    set_catchup();
    n = num_cars;
    for (i = 0; i < n; i++) {
        s16 sl = CAR(i).slot_7C6;
        NAT_AT(f->place, sl) = REC(sl).place_EE;
    }
    for (i = 0; i < n; i++) {
        index = 0;
        for (j = 0; j < n; j++) {
            index = CAR(j).slot_7C6;
            if (NAT_AT(f->place, index) == i) break;
        }
        NAT_AT(f->order, i) = index;
        if (CAR(index).kind == 2) NAT_AT(f->human, nhum++) = index;
        else NAT_AT(f->drone, ndr++) = index;
    }
    for (i = 0; i < ndr; i++) REC(f->drone[i]).weight_index = i;

    if (gstate & 8u) {
        for (i = 0; i < n; i++) {
            index = CAR(i).slot_7C6;
            if (CAR(index).kind == 1) CAR(index).drone_scale_7EC = 1.0f;
        }
        return;
    }
    if (ndr == 0) return;
    if (race_clock < 5.0f) {
        for (i = 0; i < ndr; i++) {
            j = (s16)(ndr - i - 1);
            CAR(f->drone[i]).time_boost = (f32)j * 0.02f + 0.98f;
            CAR(f->drone[i]).drone_scale_7EC = 1.0f;
        }
        return;
    }
    for (i = 0; i < n; i++) {
        index = CAR(i).slot_7C6;
        NAT_AT(f->pairs, index) = 0;
        for (j = i; j < n; j++) {
            index2 = CAR(j).slot_7C6;
            if (index == index2) {
                NAT_AT(NAT_AT(f->dist, index), index2) = 100000000.0f;
            } else {
                f32 d;
                for (k = 0; k < 3; k++)
                    f->delta[k] = REC(index).pos[k] - REC(index2).pos[k];
                d = f->delta[0] * f->delta[0] + f->delta[1] * f->delta[1] + f->delta[2] * f->delta[2];
                NAT_AT(NAT_AT(f->dist, index2), index) = d;
                NAT_AT(NAT_AT(f->dist, index), index2) = d;
            }
        }
    }
    for (i = 0; i < ndr; i++) CAR(f->drone[i]).drone_target = f->drone[i];
    for (i = 0; i < nhum; i++)
        for (j = (s16)(i + 1); j < nhum; j++)
            if (NAT_AT(NAT_AT(f->dist, f->human[i]), f->human[j]) < 4900.0f) {
                s16 *a = &NAT_AT(f->pairs, f->human[i]);
                s16 *b;
                *a = (s16)(*a + 10);
                b = &NAT_AT(f->pairs, f->human[j]);
                *b = (s16)(*b + 10);
            }
    for (i = 0; i < nhum; i++) {
        s16 my_place;
        s16 i2 = -1, i3 = -1;

        if (!(NAT_AT(f->pairs, f->human[i]) < 10)) continue;
        index = f->human[i];
        my_place = f->place[index];
        if (my_place > 0) {
            j = NAT_AT(f->order, my_place - 1);
            if (CAR(j).kind == 1 && NAT_AT(f->pairs, j) == 0) i2 = j;
        }
        if (my_place < n - 1) {
            j = NAT_AT(f->order, my_place + 1);
            if (CAR(j).kind == 1 && NAT_AT(f->pairs, j) == 0) i3 = j;
        }
        if (i2 != -1 && i3 != -1) {
            if (NAT_AT(NAT_AT(f->dist, i3), index) < NAT_AT(NAT_AT(f->dist, i2), index)) i2 = i3;
        } else if (i2 == -1) {
            i2 = i3;
        }
        if (i2 != -1) {
            NAT_AT(f->pairs, index) = (s16)(NAT_AT(f->pairs, index) + 1);
            NAT_AT(f->pairs, i2) = (s16)(NAT_AT(f->pairs, i2) + 1);
            CAR(i2).drone_target = index;
        }
    }
    for (i = 0; i < n; i++) {
        index = CAR(i).slot_7C6;
        if (CAR(index).s7CA) steer(f, index, n, nhum);
    }
}

PPRet pp_thunk_race_drone_catchup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_drone_catchup();
    return r;
}
const PPPortInfo pp_info_race_drone_catchup = { "race_drone_catchup", 0x800F93A0u, "", 'v', 32, pp_thunk_race_drone_catchup, 'h' };
