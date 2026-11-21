/*
 * ai_path_search — scores the four AI paths against the car and fills in
 * the car's position along the chosen path.
 *
 * nav (the AI navigation record, the block of the car's game record from nav_along): nav_along the distance along the segment, nav_across across,
 * cross across of the next segment, nav_seg_len the segment length, nav_switch_time the time of the last path switch, the point (high half of
 * nav_point), nav_switch_flag the switch flag, the selected path (high half of route) and the preferred path (its low half). When the flag argument is set,
 * more than half a second has passed since the last search and it is this car's turn in the round-robin list (rr_idx steps through rr_list), every path
 * is scored from the nearest point to the car (ai_path_nearest): closeness to the line, how well the car's speed matches the point's speed flag, a
 * bonus for the preferred path and one for matching the heading. The first best score wins and, if it differs from the current path, switches the
 * navigation record to it. Finally the segment vector, its normalised length and the car's offset along and across it are computed. Constants
 * 0.5, 400, 10 and 1 are ROM immediates. The path-count word rr_count is read as a halfword (its high half), as in the ROM.
 *
 * ROM: 0x800E451C (1588 bytes)
 * Native: takes the Car and its CarData; the points are ai_route_point(path, index), the ROM floats ai_path_consts; the segment vector is a local pair that vec2_normalize
 * normalises in place; ai_path_search (the registry entry the ROM callers use) takes the addresses of the car and of the navigation record.
 *
 * dc-direct: 0x800E4300=ai/ai_path_nearest.c, 0x800B9338=track/path_point_next.c, 0x800BDD90=math/vec2_normalize.c
 */
#include <math.h>
#include "ai/ai.h"
#include "ai/ai_route.h"
#include "native/nat_bounds.h"

#undef path_point_next
#undef vec2_normalize

s16 path_point_next(s16 point, s16 path);
f32 pp_vec2_normalize(f32 *v);
s32 pp_ai_path_nearest(const s16 *pos, s32 a_prev, s32 a_pt, s32 a_row, s32 a_cur);
void pp_ai_path_search(s32 flag, Car *car, CarData *nav);

/* the point index and the path of the navigation record: the high halves of the words nav_point and route */
static s16 point_of(const CarData *g) { return (s16)((u32)g->nav_point >> 16); }
static s16 path_of(const CarData *g) { return (s16)((u32)g->route >> 16); }
static s16 preferred_path_of(const CarData *g) { return (s16)((u32)g->route & 0xFFFFu); }

void pp_ai_path_search(s32 flag, Car *car, CarData *nav)
{
    s16 pos[3];
    f32 v[2];
    f32 now;
    s16 path;
    s16 n1;
    NlRoutePt8 p0;
    NlRoutePt8 p1;
    NlRoutePt8 p2;
    f32 dx, dz;

    if (nav->nav_switch_flag >= 0) {
        nav->nav_switch_flag = -1;
        nav->nav_switch_time = race_clock;
    }
    now = race_clock;
    if (flag != 0 && now - unk_80154188.unk_8 > 0.5f && (unk_80154182 == -1 || car->slot_7C6 == NAT_AT(rr_list, unk_80154182))) {
        s16 i = 0;
        s16 best = 0, sel = -1;
        f32 best_score = 0.0f;
        f32 cx, cz;
        f32 vx, vy, vz;
        f32 len;
        f32 dir0, dir1, dir2;
        f32 thr;
        f32 tot;
        f32 tm;
        s16 cur;

        if ((s16)((u32)rr_count >> 16) > 0) {
            do {
                unk_80154182 = (s16)(unk_80154182 + 1);
                if (!(unk_80154182 < (s16)((u32)rr_count >> 16)))
                    unk_80154182 = 0;
                if (NAT_AT(cars, NAT_AT(rr_list, unk_80154182)).s7CA != 0)
                    break;
                i = (s16)(i + 1);
            } while (i < (s16)((u32)rr_count >> 16));
        }
        unk_80154188.unk_8 = now;
        cx = car->reckonRWR[0];
        cz = car->reckonRWR[2];
        vx = car->RWV_x_220;
        vy = car->RWV_y;
        vz = car->RWV_z_228;
        len = vx * vx + vz * vz;
        if (len < ai_path_consts[AI_HEADING_MIN_SQ]) {
            dir2 = 0.0f;
            dir0 = 0.0f;
            dir1 = 0.0f;
        } else {
            f32 inv = 1.0f / sqrtf(len);

            dir2 = inv;
            dir1 = vz * inv;
            dir0 = vx * inv;
        }
        thr = ai_path_consts[AI_SPEED_MATCH_TOLERANCE];
        tot = vy * vy + len;
        tm = now;
        for (cur = 0; cur != 4; cur++) {
            f32 score = 0.0f;
            s16 pi;
            NlRoutePt8 q0, q1;
            f32 pz, px, qz, qx, fl, sp, e;

            pos[0] = (s16)pp_f2i_s32(car->reckonRWR[0]);
            pos[1] = (s16)pp_f2i_s32(car->reckonRWR[1]);
            pos[2] = (s16)pp_f2i_s32(car->reckonRWR[2]);
            pi = (s16)pp_ai_path_nearest(pos, (s32)path_of(nav), (s32)point_of(nav), (s32)car->last_cp, (s32)cur);
            q0 = ai_route_point(cur, pi);
            pz = (f32)q0.z;
            px = (f32)q0.x;
            q1 = ai_route_point(cur, path_point_next(pi, cur));
            dz = pz - cz;
            dx = px - cx;
            qz = (f32)q1.z;
            qx = (f32)q1.x;
            if (dz * dz + dx * dx < 400.0f) {
                f32 ex = px - qx, ez = pz - qz, nz = -ez;
                f32 l = sqrtf(ex * ex + nz * nz);

                if (ai_path_consts[AI_LINE_MIN_LENGTH] < l) {
                    f32 d = fabsf((ex * cz + nz * cx) + (px * ez - pz * ex)) / l;

                    if (d < 10.0f)
                        score = 1.0f - d * ai_path_consts[AI_LINE_DISTANCE_SCALE];
                }
            }
            fl = (f32)ai_route_point(cur, pi).speed;
            sp = fl * ai_path_consts[AI_SPEED_FLAG_UNIT_SCORE];
            e = fabsf(tot - sp * sp);
            if (e < thr)
                score = score + (1.0f - e / thr) * 0.5f;
            if (cur == preferred_path_of(nav))
                score = score + 1.0f;
            if (dir2 == 0.0f) {
                score = score + 1.0f;
            } else {
                f32 sz = qz - pz, sx = qx - px;
                f32 inv = 1.0f / sqrtf(sz * sz + sx * sx);

                score = score + ((dir1 * (sz * inv) + dir0 * (sx * inv)) + 1.0f) * 0.5f;
            }
            if (best_score < score) {
                best_score = score;
                best = pi;
                sel = cur;
            }
        }
        if (sel != -1 && sel != path_of(nav)) {
            nav->nav_point = (s32)(((u32)(u16)best << 16) | ((u32)nav->nav_point & 0xFFFFu));
            nav->nav_switch_flag = -1;
            nav->route = (s32)(((u32)(u16)sel << 16) | ((u32)nav->route & 0xFFFFu));
            nav->nav_switch_time = tm;
        }
    }
    path = path_of(nav);
    p0 = ai_route_point(path, point_of(nav));
    n1 = path_point_next(point_of(nav), path_of(nav));
    p1 = ai_route_point(path_of(nav), n1);
    v[0] = (f32)(p1.x - p0.x);
    v[1] = (f32)(p1.z - p0.z);
    nav->nav_seg_len = pp_vec2_normalize(v);
    dx = car->RWR[0] - (f32)p0.x;
    dz = car->RWR[2] - (f32)p0.z;
    nav->nav_along = v[0] * dx + dz * v[1];
    nav->nav_across = dx * v[1] - v[0] * dz;
    p2 = ai_route_point(path_of(nav), path_point_next(n1, path_of(nav)));
    nav->cross = (f32)(p2.x - p0.x) * v[1] - v[0] * (f32)(p2.z - p0.z);
}

/* the registry entry: the car and the navigation record (the block of its game record from nav_along) as addresses */
void ai_path_search(u32 flag, u32 car, u32 nav)
{
    pp_ai_path_search((s32)flag, (Car *)nat_ptr(car), (CarData *)((u8 *)nat_ptr(nav) - offsetof(CarData, nav_along)));
}
