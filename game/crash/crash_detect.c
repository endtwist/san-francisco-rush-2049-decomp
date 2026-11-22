/*
 * crash_detect — per-car crash detection, run after the physics step.
 *
 * Called once per car; rec is the car's CarData record (game_car[car->slot_7C6]).
 * Does nothing while rec->pl_excluded is set (car finished or out). Then:
 * 1. Wheel load levels: each wheel's load (tpcomp) is compared with the three floors crash_load_floor_1..3;
 *    car->thumpflag_642_ = highest level reached (0..3), car->collision_mask = mask of wheels that raised it.
 * 2. Body impact: the body speed |F| is reduced when 3 or 4 of the four corner forces are long
 *    (crash_corner_ratio, crash_corner_cut_4, crash_corner_cut_3).
 * 3. Outside game mode 6 it sets the crash byte car->enabled = 1 when that speed exceeds
 *    car->crashthreshold, the forward speed magvel exceeds 400, or the spin rate W_y is beyond +/-10.
 *    A human car (kind == 2) is exempt while human_nocrash is set.
 * 4. Roof: car->topscrape_641_ = 0; when one of four corner heights is below -700, a roof score of 1..3 is built
 *    from the four wheel gaps and, for slow, near-stationary or upside-down cars (thresholds 5, 40, 100 with
 *    crash_roof_up_slow and crash_roof_up_fast), the car crashes and car->topscrape_641_ may be set.
 *    In game modes 4 and 6 a first crash also calls the battle overlay's hit event.
 *
 * ROM: 0x800E0B20 (1580 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#include "crash/crash.h"

f32 pp_vec3_length(const f32 *v);

/* the crash statement block of the ROM: the caller has checked car->enabled == 0 */
static void crash_set(Car *car)
{
    s32 slot = car->slot_7C6;
    s32 slot8 = (s8)slot;

    if (game_mode == 6 || game_mode == 4)
        pp_call_v(0x803914B4u, "iii", "overlay_803914B4", 3, pp_ai((u32)slot8), pp_ai((u32)slot8), pp_ai((u32)-1));   /* battle overlay: hit event */
    car->enabled = 1;
}

void crash_detect(Car *car)
{
    CarData *rec;
    f32 loads[4];
    f32 corner_len[4];
    f32 floor1, floor2, floor3;
    s32 level = 0;
    s32 mask = 0;
    s32 w;
    f32 speed;
    f32 limit;
    int hit = 0;
    f32 roof = 0.0f;

    rec = &game_car[NAT_IDX(car->slot_7C6, 6)];
    if (rec->pl_excluded != 0)
        return;

    /* 1. wheel load levels */
    floor1 = crash_load_floor_1;
    floor2 = crash_load_floor_2;
    floor3 = crash_load_floor_3;
    loads[0] = car->tpcomp_0;
    loads[1] = car->tpcomp_1;
    loads[2] = car->tpcomp_2;
    loads[3] = car->tpcomp_3;
    for (w = 0; w < 4; w++) {
        f32 f = loads[w];

        if (floor3 < f && level < 3) {
            mask = (s16)(mask | (1 << w));
            level = 3;
        } else if (floor2 < f && level < 2) {
            mask = (s16)(mask | (1 << w));
            level = 2;
        } else if (floor1 < f && level <= 0) {
            mask = (s16)(mask | (1 << w));
            level = 1;
        }
    }
    car->collision_mask = (s16)mask;
    car->thumpflag_642_ = (s8)level;

    /* 2. body impact */
    speed = pp_vec3_length(&car->F_x_10);
    limit = car->crashthreshold;
    if (limit < speed) {
        f32 long_limit = limit * crash_corner_ratio;
        f32 sum = 0.0f;
        s32 n = 0;
        s32 k;

        corner_len[0] = pp_vec3_length(&car->TIREFORCE_0_x);
        corner_len[1] = pp_vec3_length(&car->TIREFORCE_1_x_70);
        corner_len[2] = pp_vec3_length(&car->TIREFORCE_2_x);
        corner_len[3] = pp_vec3_length(&car->TIREFORCE_3_x_88);
        for (k = 0; k < 4; k++) {
            if (long_limit < corner_len[k]) {
                sum = sum + corner_len[k];
                n++;
            }
        }
        if (n >= 4)
            speed = speed - sum * crash_corner_cut_4;
        else if (n >= 3)
            speed = speed - sum * crash_corner_cut_3;
    }

    /* 3. impact / overspeed / spin (not in battle) */
    if (game_mode != 6) {
        if (car->crashthreshold < speed)
            hit = 1;
        else if (400.0f < car->magvel_3F0)
            hit = 1;
        else {
            f32 spin = car->W_y_50;

            if (10.0f < spin || spin < -10.0f)
                hit = 1;
        }
    }
    if (hit && car->enabled == 0 && !(car->kind == 2 && human_nocrash != 0))
        car->enabled = 1;

    /* 4. roof */
    car->topscrape_641_ = 0;
    if (car->BODYFORCE_2_y_E0 < -700.0f || car->BODYFORCE_3_y < -700.0f || car->BODYFORCE_0_y_C8 < -700.0f
        || car->BODYFORCE_1_y < -700.0f) {
        f32 c;

        roof = 1.0f;
        c = car->wheel_gap[1];
        if (3.0f < c && c < 5.0f) {
            c = car->wheel_gap[2];
            if (3.0f < c && c < 5.0f)
                roof = 1.0f + 1.0f;
        }
        c = car->wheel_gap[0];
        if (3.0f < c && c < 5.0f) {
            c = car->wheel_gap[3];
            if (3.0f < c && c < 5.0f)
                roof = roof + 1.0f;
        }
    }
    if (0.0f < roof && car->UV_11_2FC < crash_roof_up_slow && car->magvel_3F0 < 5.0f) {
        if (car->enabled != 0)
            return;
        crash_set(car);
        return;
    }
    if (2.0f <= roof && car->magvel_3F0 < 40.0f) {
        if (car->enabled != 0)
            return;
        crash_set(car);
        return;
    }
    if (!(2.0f <= roof))
        return;
    if (!(car->UV_11_2FC < crash_roof_up_fast))
        return;
    if (car->magvel_3F0 < 100.0f && car->enabled == 0)
        crash_set(car);
    car->topscrape_641_ = 1;
}

PPRet pp_thunk_crash_detect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    crash_detect((Car *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_crash_detect = { "crash_detect", 0x800E0B20u, "i", 'v', 32, pp_thunk_crash_detect, 'h' };
