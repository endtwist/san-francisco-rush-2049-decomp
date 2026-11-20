/*
 * car_orient_on_path — works out a car's orientation from its route.
 *
 * Given a mode, an index, a path and a matrix, it reads the route's points
 * (0x801407F4, road records at 0x80151CE8, 0x8012E5E8), calls
 * trk_surface_probe for the road under the car, and builds the heading with
 * matrix_heading, sinf, cosf, asin_acos_kernel and mat3_rot02, normalising with
 * vec3_normalize_safe.
 *
 * ROM: 0x800C46D0 (1484 bytes)
 *
 * Native: the route and road tables are typed views the thunk gathers (RoadPointV lists, RoadView, native/nat_track_b6.h); the matrix is a
 * native f32[9]; the callees that are not native calls stay registry calls with the matrix and the locals as addresses.
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef car_orient_on_path    /* rom_calls.h: the registry call of this function */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_track_b6.h"

#define ROAD_LIST_N 256     /* the points of a road descriptor's list the thunk gathers (the code reads the lists of other descriptors without their counts) */
#define ROUTE_SET_N 1024    /* the 8-byte points of a route set the thunk gathers */
#define ROUTE_PTS_N 816     /* the 6-byte points of the route block (4,896 bytes) */

void car_orient_on_path(s32 mode, s32 idx, s32 path, f32 (*m)[3], const RoadPointV *route_pts, const RoadPointV *route_set, const RoadView *road);

/* car_orient_on_path @ 0x800C46D0: the orientation of a car on a point of a path; path < 0 reads the route block, mode 0 the route set
 * `path`, any other mode the road descriptor `path` */
void car_orient_on_path(s32 mode, s32 idx, s32 path, f32 (*m)[3], const RoadPointV *route_pts, const RoadPointV *route_set, const RoadView *road)
{
    f32 v0[3];
    f32 dir[3];
    f32 probe[4];
    f32 heading[1];
    f32 ang;
    f32 s;
    f32 c;
    f32 len;
    u32 v0_addr, dir_addr, probe_addr, heading_addr, m_addr;

    if (path < 0) {
        const RoadPointV *p0 = &route_pts[nat_idx(idx, ROUTE_PTS_N)];
        const RoadPointV *p1;

        v0[0] = (f32)p0->x;
        v0[1] = (f32)p0->y;
        v0[2] = (f32)p0->z;
        if (idx + 1 == map_net) {
            const RoadPointV *t = &route_pts[nat_idx(checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)].node, ROUTE_PTS_N)];

            dir[0] = (f32)(t->x - p0->x);
            dir[1] = (f32)(t->y - p0->y);
            dir[2] = (f32)(t->z - p0->z);
        } else {
            p1 = &route_pts[nat_idx(idx + 1, ROUTE_PTS_N)];
            dir[0] = (f32)(p1->x - p0->x);
            dir[1] = (f32)(p1->y - p0->y);
            dir[2] = (f32)(p1->z - p0->z);
        }
    } else if (mode == 0) {
        const RoadPointV *p0 = &route_set[nat_idx(idx, ROUTE_SET_N)];
        const RoadPointV *p1;

        v0[0] = (f32)p0->x;
        v0[1] = (f32)p0->y;
        v0[2] = (f32)p0->z;
        if (idx + 1 == route_count(path)) {
            p1 = &route_set[nat_idx(cp_first_point(&checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)], path), ROUTE_SET_N)];
        } else {
            p1 = &route_set[nat_idx(idx + 1, ROUTE_SET_N)];
        }
        dir[0] = (f32)(p1->x - p0->x);
        dir[1] = (f32)(p1->y - p0->y);
        dir[2] = (f32)(p1->z - p0->z);
    } else {
        const RoadBranchV *br = road_branch(road, path);
        const RoadPointV *p0 = &br->points[nat_idx(idx, ROAD_LIST_N)];
        const RoadPointV *p1;

        v0[0] = (f32)p0->x;
        v0[1] = (f32)p0->y;
        v0[2] = (f32)p0->z;
        if (idx + 1 == br->num_points) {
            s32 a1 = br->prev;

            if (a1 >= 0)
                p1 = &road_branch(road, a1)->points[nat_idx(br->prev_pos, ROAD_LIST_N)];
            else
                p1 = &route_pts[nat_idx(br->prev_pos, ROUTE_PTS_N)];
        } else {
            p1 = p0 + 1;
        }
        dir[0] = (f32)p1->x - v0[0];
        dir[1] = (f32)p1->y - v0[1];
        dir[2] = (f32)p1->z - v0[2];
    }
    v0_addr = nat_local_addr(v0, sizeof v0);
    dir_addr = nat_local_addr(dir, sizeof dir);
    probe_addr = nat_local_addr(probe, sizeof probe);
    heading_addr = nat_local_addr(heading, sizeof heading);
    m_addr = nat_map_n64(m);
    vec3_normalize_safe(dir_addr);
    if (trk_surface_probe(v0_addr, probe_addr, m_addr) != 0) {
        ang = asin_acos_kernel(dir[0], 0);
        if (dir[2] < 0.0f)
            ang = unk_80123F84 - ang;
        matrix_heading(m_addr, heading_addr);
        s = rom_sinf(ang + heading[0]);
        c = rom_cosf(ang + heading[0]);
    } else {
        len = sqrtf(dir[2] * dir[2] + dir[0] * dir[0]);
        s = dir[1];
        if (dir[2] < 0.0f)
            s = -dir[1];
        m[0][0] = 1.0f;
        m[1][2] = -s;
        m[0][1] = 0.0f;
        m[0][2] = 0.0f;
        m[1][0] = 0.0f;
        m[1][1] = len;
        m[2][0] = 0.0f;
        m[2][1] = s;
        m[2][2] = len;
        s = dir[0];
        c = dir[2];
    }
    mat3_rot02(-s, c, m_addr);
    nat_local_release(v0);
    nat_local_release(dir);
    nat_local_release(probe);
    nat_local_release(heading);
}

PPRet pp_thunk_car_orient_on_path(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 mode = (s32)a[0].v.i, idx = (s32)a[1].v.i, path = (s32)a[2].v.i;
    RoadPointV *rpts = nt_get_points(nat_map_n64(route_pts), ROUTE_PTS_N);
    RoadPointV *set = NULL;
    RoadView road = { 0, NULL };

    if (path >= 0 && mode == 0)
        set = nt_get_points_stride(nt_points_addr(routes[nat_idx(path, 4)].points), ROUTE_SET_N, 8);
    else if (path >= 0) {
        nt_road_gather(&road, 1, 256);
        for (s32 b = 0; b < road.count; b++) {
            u32 lp = nt_word(nat_map_n64(road_graph.branches) + 16u * (u32)b + 12u);

            if (lp != 0) {
                free((void *)road.branch[b].points);
                road.branch[b].points = nt_get_points(lp, ROAD_LIST_N);
            }
        }
    }
    car_orient_on_path(mode, idx, path, (f32 (*)[3])nat_ptr(a[3].v.i), rpts, set, &road);
    if (road.branch)
        nt_road_free(&road);
    free(set);
    free(rpts);
    return r;
}
const PPPortInfo pp_info_car_orient_on_path = { "car_orient_on_path", 0x800C46D0u, "iiii", 'v', 32, pp_thunk_car_orient_on_path, 'g' };
