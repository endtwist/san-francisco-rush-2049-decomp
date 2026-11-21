/*
 * ai_steer_target — turns the AI's path target into a steering target and
 * target speed, with traffic avoidance.
 *
 * The target point is moved into the car's frame. Three early exits
 * (idt_638_ clear or speed below a constant; speed below half the point's
 * speed flag; target behind the car) replace the target with the local
 * vector and reset the previous target. Otherwise the target is scaled to
 * speed * dt and every other car within a distance limit and ahead of this
 * one reduces a factor k (full speed far away, a smaller one close in),
 * which slows the target speed and nudges the target sideways (x). The
 * point's type byte then picks how the new target blends with the
 * previous one and the stored base. avoid_ok records whether the car may
 * keep avoiding (cleared when a mode-2 car is alongside).
 * ROM quirks kept: the respawn test reads the respawn word of the last other car the
 * loop looked at, not of this car; the car count is a signed byte and the
 * distance test is !(limit < d2), so NaN passes.
 *
 * ROM: 0x800E398C (2396 bytes)
 * Native: n is the car's slot; the car is cars[n] and its navigation record game_car[n] (nav_target_speed, the target point nav_target_328 ..), the previous target and the stored base
 * ai_prev[n] / ai_base[n], the point the route position names ai_route_point, the ROM floats ai_path_consts; the avoidance factor is a local float the slow-factor callee
 * lowers. ai_steer_target (the registry entry the ROM callers use) takes the slot as a register value.
 *
 * dc-direct: 0x800A61B0=math/mat3_mul_vec3.c, 0x8008B3C8=math/vec3_length.c, 0x800BEE2C=camera/ai_moving_body_slow_factor.c
 */
#include <math.h>
#include "ai/ai.h"
#include "ai/ai_route.h"
#include "native/nat_bounds.h"

#undef mat3_mul_vec3
#undef vec3_length
#undef ai_moving_body_slow_factor

void (mat3_mul_vec3)(const f32 *vec, f32 *out, const f32 *mat);
f32 pp_vec3_length(const f32 *v);
void ai_moving_body_slow_factor(const Car *car, f32 *out);
void pp_ai_steer_target(s32 n_in);

_Static_assert(offsetof(CarData, unk_330) == offsetof(CarData, nav_target_328) + 2 * sizeof(f32) && offsetof(CarData, unk_32C) == offsetof(CarData, nav_target_328) + sizeof(f32),
               "the target point is not three consecutive floats");
_Static_assert(offsetof(Car, reckon_UV_22) == offsetof(Car, reckon_UV_00) + 8 * sizeof(f32) && offsetof(Car, reckon_UV_20_7B8) == offsetof(Car, reckon_UV_00) + 6 * sizeof(f32),
               "the car's basis is not nine consecutive floats");

/* the point index and the path of the navigation record: the high halves of the words nav_point and route */
static s16 point_of(const CarData *g) { return (s16)((u32)g->nav_point >> 16); }
static s16 path_of(const CarData *g) { return (s16)((u32)g->route >> 16); }

static void clear_vec(f32 *v)
{
    v[0] = 0.0f;
    v[1] = 0.0f;
    v[2] = 0.0f;
}

void pp_ai_steer_target(s32 n_in)
{
    s16 n = (s16)n_in;
    Car *car = &NAT_AT(cars, n);
    CarData *rec = &NAT_AT(game_car, n);
    f32 *target = &rec->nav_target_328;
    f32 *prev = NAT_AT(ai_prev, n).v;
    f32 *base = NAT_AT(ai_base, n).v;
    const Car *last = car;
    f32 d[3], l[3];
    NlRoutePt8 pt;
    f32 f;
    u32 k;

    for (k = 0; k < 3; k++)
        d[k] = target[k] - car->reckonRWR[k];
    mat3_mul_vec3(d, l, &car->reckon_UV_00);
    if (car->idt_638_ == 0.0f || car->magvel_3F0 < ai_path_consts[AI_STEER_MIN_SPEED]) {
        car->avoid_ok = 0;
        l[0] = 0.0f;
        rec->nav_target_speed = 100.0f;
        for (k = 0; k < 3; k++)
            target[k] = l[k];
        clear_vec(prev);
        return;
    }
    pt = ai_route_point(path_of(rec), point_of(rec));
    f = (f32)pt.speed * ai_path_consts[AI_SPEED_FLAG_UNIT];
    if (car->magvel_3F0 < f * 0.5f) {
        NlRoutePt8 pt2;

        l[0] = l[0] * ai_path_consts[AI_SLOW_TARGET_X];
        pt2 = ai_route_point(path_of(rec), point_of(rec));
        rec->nav_target_speed = (f32)pt2.speed * ai_path_consts[AI_SPEED_FLAG_UNIT] * 1.5f;
        for (k = 0; k < 3; k++)
            target[k] = l[k];
        clear_vec(prev);
        car->avoid_ok = 0;
        return;
    }
    if (l[2] < fabsf(l[0] + l[0])) {
        for (k = 0; k < 3; k++)
            target[k] = l[k];
        clear_vec(prev);
        car->avoid_ok = 0;
        return;
    }
    {
        f32 len = pp_vec3_length(l);
        f32 g = car->magvel_3F0 * car->dt_634_ / len;
        f32 t[3], raw[3], mypos[3];
        f32 factor = 1.0f;          /* k lives in memory: the slow-factor callee gets its address */
        f32 kf;
        s16 avoid = 1;
        s16 i;
        s8 ty;
        f32 p0;

        for (k = 0; k < 3; k++) {
            t[k] = l[k] * g;
            raw[k] = t[k];
        }
        for (k = 0; k < 3; k++)
            mypos[k] = car->reckonRWR[k];
        for (i = 0; i < num_cars; i++) {
            s16 o = NAT_AT(cars, i).slot_7C6;
            const Car *oc;
            f32 qx, qz, x;

            if (o == n)
                continue;
            oc = &NAT_AT(cars, o);
            last = oc;
            for (k = 0; k < 3; k++)
                d[k] = oc->reckonRWR[k] - mypos[k];
            mat3_mul_vec3(d, l, &car->reckon_UV_00);
            qx = l[0];
            qz = l[2];
            if (ai_path_consts[AI_AVOID_RANGE_SQ] < qz * qz + qx * qx)
                continue;
            if (oc->kind == 2 && fabsf(l[0]) < 60.0f && fabsf(l[2]) < 200.0f)
                avoid = 0;
            qz = l[2];
            qx = l[0];
            if (qz < 0.0f)
                continue;
            if (8.0f < fabsf(qx))
                continue;
            if (qz < 20.0f)
                x = ai_path_consts[AI_AVOID_CLOSE];
            else if (qz < 100.0f)
                x = 1.0f - (100.0f - qz) * ai_path_consts[AI_AVOID_RAMP];
            else
                x = 1.0f;
            if (x < factor)
                factor = x;
        }
        ai_moving_body_slow_factor(car, &factor);
        kf = factor;
        if (fabsf(t[0]) * 4.0f < fabsf(t[2])) {
            if (t[0] < 0.0f)
                t[0] = t[0] + (1.0f - kf) * 8.0f;
            else
                t[0] = t[0] - (1.0f - kf) * 8.0f;
        } else if (kf < ai_path_consts[AI_AVOID_NUDGE_LIMIT]) {
            if (t[0] < 0.0f)
                t[0] = (1.0f - kf) * 4.0f;
            else
                t[0] = -(1.0f - kf) * 4.0f;
        }
        ty = (s8)ai_route_point(path_of(rec), point_of(rec)).type;
        p0 = prev[0];
        if (p0 == 0.0f && prev[2] == 0.0f) {
            t[0] = 0.0f;
            rec->nav_target_speed = rec->nav_target_speed * (1.0f - (1.0f - kf) * ai_path_consts[AI_SPEED_CUT_FIRST]);
        } else if (ty == 5 || last->respawn >= 0) {
            t[0] = t[0] * ai_path_consts[AI_TARGET_X_KEEP];
        } else if (ty == 2 || (p0 == 0.0f && prev[2] == 0.0f)) {
            for (k = 0; k < 3; k++)
                t[k] = raw[k];
            rec->nav_target_speed = rec->nav_target_speed * (1.0f - (1.0f - kf) * ai_path_consts[AI_SPEED_CUT_TYPE_2]);
        } else if (ty == 1) {
            if (p0 == 0.0f && prev[2] == 0.0f)
                for (k = 0; k < 3; k++)
                    t[k] = raw[k];
            else
                t[0] = p0 * ai_path_consts[AI_BLEND_PREVIOUS] + raw[0] * ai_path_consts[AI_BLEND_NEW];
            rec->nav_target_speed = rec->nav_target_speed * (1.0f - (1.0f - kf) * ai_path_consts[AI_SPEED_CUT_TYPE_1]);
        } else if (ty == 3) {
            t[0] = raw[0] - base[0];
            for (k = 0; k < 3; k++)
                raw[k] = base[k];
        } else if (ty == 4) {
            t[0] = raw[0] - base[0];
        } else {
            t[0] = p0 * 0.5f + t[0] * 0.5f;
        }
        car->avoid_ok = (s8)avoid;
        for (k = 0; k < 3; k++)
            target[k] = t[k];
        for (k = 0; k < 3; k++)
            prev[k] = t[k];
        for (k = 0; k < 3; k++)
            base[k] = raw[k];
    }
}

/* the registry entry: the car's slot as a register value */
void ai_steer_target(u32 a_n)
{
    pp_ai_steer_target((s16)a_n);
}
