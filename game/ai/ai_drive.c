/*
 * ai_drive — the per-step driver for one AI car: path following, target
 * speed, throttle/brake and steering.
 *
 * Runs the path search on the car's navigation record (the block of the car's
 * game record, game_car[slot], from nav_along), advances to the next or previous path
 * point when the car has passed the end of its segment, and sets the target
 * speed (nav_target_speed) from the speed flags of the two bounding points, reduced
 * for a large sideways offset and floored at 28. A look-ahead of 80 units
 * along the path gives the target point (nav_target_328 ..), which ai_steer_target
 * then turns into a steering target. The throttle law compares the target
 * speed (scaled per difficulty, spd_mul; reversing uses a separate
 * factor table, forward travel a per-difficulty floor, spd_floor) with the car's
 * speed: gas (ai_gas[slot], car->gas) integrates the error, brake
 * (ai_brake[slot], car->brake_728) takes over below -0.75, both clamped to
 * [0,1]. Steering (ai_steer[slot], car->steer) is 1 minus the target
 * heading angle scaled by a constant. car->force is set when the car has
 * been off the path for over a second at point 11 or later, or is more
 * than 100 units along/across from it. A segment shorter than a constant
 * prints a debug message. 28, 80, 100 and 0.75 are ROM immediates.
 *
 * ROM: 0x800E4B58 (2268 bytes)
 * Native: takes the Car; the navigation record is game_car[car->slot_7C6] (CarData). The point index and the path of the car are the high halves of
 * its words nav_point and route (the model holds the words); the route's points are the loader-owned point list behind routes[path].points
 * (8 bytes each: x, y, z, speed, type). The path search, the steering target, the path point walkers, atan2f and the debug text are registry
 * calls that take the navigation record's address.
 */
#include <stddef.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "native/nat_track_b6.h"
#include "native/loaders/nl_gen.h"
#include "rom_calls.h"
#include "ai/ai.h"

#undef ai_drive

_Static_assert(offsetof(CarData, unk_330) == offsetof(CarData, nav_target_328) + 2 * sizeof(f32) && offsetof(CarData, unk_32C) == offsetof(CarData, nav_target_328) + sizeof(f32),
               "the target point is not three consecutive floats");

void ai_drive(Car *car);

#define DEBUG_TEXT 0x80120E50u   /* the ROM string the short-segment message prints */

/* the point index and the path of the navigation record: the high halves of the words nav_point and route */
static s16 point_of(const CarData *g) { return (s16)((u32)g->nav_point >> 16); }
static void point_set(CarData *g, s16 v) { g->nav_point = (s32)(((u32)(u16)v << 16) | ((u32)g->nav_point & 0xFFFFu)); }
static s16 path_of(const CarData *g) { return (s16)((u32)g->route >> 16); }

static s16 next_pt(s16 i, s16 path)
{
    return (s16)path_point_next((s32)i, (s32)path);
}

/* The route point lists are loader-owned runs behind routes[k].points: the model's pointer reaches the first record only, so the points of
 * a route are gathered once from the state (as the track functions do), a cache of the four routes for the length of the call. */
typedef struct RouteCache { NlRoutePt8 *pts[4]; s32 count[4]; } RouteCache;

static const NlRoutePt8 *route_points(RouteCache *rc, s16 path)
{
    u32 k = nat_idx(path, 4);

    if (rc->pts[k] == NULL) {
        u32 base = routes[k].points ? nat_map_n64(routes[k].points) : 0;
        s32 n = route_count((s32)k);
        s32 i;

        rc->count[k] = n;
        rc->pts[k] = (NlRoutePt8 *)calloc((size_t)(n > 0 ? n : 1), sizeof(NlRoutePt8));
        for (i = 0; i < n; i++) {
            NlRoutePt8 *pt = &rc->pts[k][i];

            pt->x = nt_get_s16(base + 8u * (u32)i);
            pt->y = nt_get_s16(base + 8u * (u32)i + 2);
            pt->z = nt_get_s16(base + 8u * (u32)i + 4);
            pt->speed = nt_get_u8(base + 8u * (u32)i + 6);
            pt->type = nt_get_u8(base + 8u * (u32)i + 7);
        }
    }
    return rc->pts[k];
}

static const NlRoutePt8 *route_point(RouteCache *rc, s16 path, s16 index)
{
    const NlRoutePt8 *pts = route_points(rc, path);

    return &pts[nat_idx(index, (u32)rc->count[nat_idx(path, 4)])];
}

static void path_search(u32 flag, Car *car, CarData *nav)
{
    rom_ai_path_search(flag, nat_map_n64(car), nat_map_n64(&nav->nav_along));
}

void ai_drive(Car *car)
{
    s32 slot = car->slot_7C6;
    RouteCache rc;
    CarData *nav = &NAT_AT(game_car, slot);
    s16 ni;
    f32 t;
    f32 k;
    f32 f0;
    f32 f1;
    f32 a;
    f32 g;
    s16 sel;
    const NlRoutePt8 *p;
    const NlRoutePt8 *q;
    s16 idx;
    f32 rem;
    f32 seg;
    f32 w;
    f32 cl;
    f32 vy;
    f32 s;
    s8 dif;
    f32 G;
    f32 B;
    f32 ang;
    f32 st;
    s32 far;
    f32 *target = &nav->nav_target_328;

    memset(&rc, 0, sizeof rc);
    path_search(1, car, nav);
    if (nav->nav_seg_len <= nav->nav_along) {
        point_set(nav, next_pt(point_of(nav), path_of(nav)));
        nav->nav_switch_time = race_clock;
        path_search(0, car, nav);
    } else if (nav->nav_along < 0.0f) {
        point_set(nav, (s16)path_point_prev((s32)point_of(nav), (s32)path_of(nav)));
        path_search(0, car, nav);
    }
    ni = next_pt(point_of(nav), path_of(nav));
    t = nav->nav_along / nav->nav_seg_len;
    if (t < 0.0f)
        t = 0.0f;
    else if (1.0f < t)
        t = 1.0f;
    k = unk_80124454;
    f0 = (f32)route_point(&rc, path_of(nav), point_of(nav))->speed * k;
    f1 = (f32)route_point(&rc, path_of(nav), ni)->speed * k;
    nav->nav_target_speed = (f1 - f0) * t + f0;
    a = nav->nav_across;
    a = 0.0f < a ? a : -a;
    if (a < unk_80124458)
        g = 1.0f;
    else if (80.0f < a)
        g = unk_8012445C;
    else
        g = 1.0f - a * a * unk_80124460;
    nav->nav_target_speed = nav->nav_target_speed * g;
    if (nav->nav_target_speed < 28.0f)
        nav->nav_target_speed = 28.0f;

    /* look-ahead along the selected path */
    sel = path_of(nav);
    p = route_point(&rc, sel, point_of(nav));
    idx = next_pt(point_of(nav), sel);
    q = route_point(&rc, path_of(nav), idx);
    rem = nav->nav_along + 80.0f;
    rem = rem - nav->nav_seg_len;
    seg = nav->nav_seg_len;
    while (0.0f < rem) {
        f32 dx;
        f32 dy;
        f32 dz;

        p = q;
        idx = next_pt(idx, path_of(nav));
        q = route_point(&rc, path_of(nav), idx);
        dx = (f32)(q->x - p->x);
        dy = (f32)(q->y - p->y);
        dz = (f32)(q->z - p->z);
        seg = sqrtf(dx * dx + dy * dy + dz * dz);
        rem = rem - seg;
    }
    if (seg < unk_80124464) {
        text_color_set(5);
        text_draw(0x50, 0xA0, DEBUG_TEXT);
        w = 1.0f;
    } else {
        w = (seg + rem) / seg;
    }
    if (w < 0.0f)
        w = 0.0f;
    else if (1.0f < w)
        w = 1.0f;
    target[0] = (f32)(q->x - p->x) * w + (f32)p->x;
    target[1] = (f32)(q->y - p->y) * w + (f32)p->y;
    target[2] = (f32)(q->z - p->z) * w + (f32)p->z;
    rom_ai_steer_target((s32)car->slot_7C6);

    /* throttle law (0x800E5074..0x800E52C4) */
    vy = car->RWV_y;
    s = nav->nav_target_speed;
    dif = unk_8015439C.unk_2C;
    if (vy < 0.0f) {
        s = s * spd_mul[nat_idx(dif, 4)];
    } else {
        f32 fl = spd_floor[nat_idx(dif, 4)];

        if (s < fl)
            s = fl;
    }
    s = s * car->drone_scale_7EC;
    slot = car->slot_7C6;
    if (dif < 2 && (car->tire0_slipflag == 40 || car->tire1_slipflag == 40)) {
        NAT_AT(ai_gas, slot) = 0.0f;
        G = NAT_AT(ai_gas, slot);
        NAT_AT(ai_brake, slot) = 0.0f;
    } else {
        f32 vx = car->RWV_x_220;
        f32 vz = car->RWV_z_228;
        f32 want = s * ai_speed_scale;
        f32 have = sqrtf(vx * vx + vy * vy + vz * vz);
        f32 e = want - have;

        if (want < have)
            e = e * 0.5f;
        NAT_AT(ai_gas, slot) = NAT_AT(ai_gas, slot) + e * ai_throttle_int_gain;
        G = NAT_AT(ai_gas, slot);
        if (G < -0.75f)
            NAT_AT(ai_brake, slot) = NAT_AT(ai_brake, slot) - (G + 0.75f) / 4.0f;
        else
            NAT_AT(ai_brake, slot) = 0.0f;
    }
    if (G < 0.0f) {
        NAT_AT(ai_gas, slot) = 0.0f;
        G = NAT_AT(ai_gas, slot);
    } else if (1.0f < G) {
        NAT_AT(ai_gas, slot) = 1.0f;
        G = NAT_AT(ai_gas, slot);
    }
    B = NAT_AT(ai_brake, slot);
    if (B < 0.0f)
        NAT_AT(ai_brake, slot) = 0.0f;
    else if (1.0f < B)
        NAT_AT(ai_brake, slot) = 1.0f;
    car->gas = G;
    car->brake_728 = NAT_AT(ai_brake, slot);

    /* steering */
    slot = car->slot_7C6;
    target[0] = target[0] * (car->dt_634_ * unk_80124470);
    ang = rom_atan2f(nav->unk_330, target[0]);
    if (ang < 0.0f) {
        cl = 0.0f;
    } else {
        f32 pi = unk_80124474;

        cl = pi < ang ? pi : ang;
    }
    st = 1.0f - cl * unk_80124478;
    NAT_AT(ai_steer, slot) = st;
    car->steer = st;
    far = 0;
    if (1.0f < race_clock - nav->nav_switch_time)
        far = 1;
    if (far)
        car->force = (s16)(point_of(nav) >= 11);
    else
        car->force = 0;
    if (100.0f < fabsf(nav->nav_along) || 100.0f < fabsf(nav->nav_across))
        car->force = 1;
    {
        s32 r;

        for (r = 0; r < 4; r++)
            free(rc.pts[r]);
    }
}

PPRet pp_thunk_ai_drive(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    ai_drive((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_ai_drive = { "ai_drive", 0x800E4B58u, "i", 'v', 32, pp_thunk_ai_drive, 'h' };
