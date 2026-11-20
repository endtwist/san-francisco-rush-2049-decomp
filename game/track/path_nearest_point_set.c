/*
 * path_nearest_point_set — snaps a car's route marker to the nearest path point of its section.
 *
 * The reference point is entry "point" of the point list of road descriptor
 * `selector`, or of the route points route_pts when selector is negative. It searches the 8-byte search points of the car's
 * path (0x8012E5EC, range from the waypoint indices of the state's next and
 * previous waypoints) for the one nearest to it, then steps that point forward
 * once per player index with path_point_next and calls car_route_marker_init
 * with the result.
 *
 * ROM: 0x800C4CF8 (624 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"
#include "rom_calls.h"

#undef path_nearest_point_set /* rom_calls.h: the registry call macro of this function */

void path_nearest_point_set(Car *state, s16 selector, s16 point, const RoadPointV *ref, const RoadPointV *search);

/* the path (route set) of the car's slot: the halfword at the start of its route word */
static s16 car_path(const Car *state)
{
    return (s16)(game_car[nat_idx(state->slot_7C6, 6)].route >> 16);
}

/* the point indices [start, stop) of the car's path that are searched: from the first point of the checkpoint last_cp up to the
 * path's point count, or up to the first point of next_cp when that checkpoint is not behind it */
static void scan_range(const Car *state, s16 path, s32 *start, s32 *stop)
{
    if (state->next_cp < state->last_cp)
        *stop = route_count(path);
    else
        *stop = cp_first_point(&checkpoints[nat_idx(state->next_cp, 10)], path);
    *start = cp_first_point(&checkpoints[nat_idx(state->last_cp, 10)], path);
}

/* ref: the point list the reference point is taken from (the list of road descriptor `selector`, or route_pts when selector is
 * negative); search: the points of the car's path (routes[path]), at least up to the end of the scanned range */
void path_nearest_point_set(Car *state, s16 selector, s16 point, const RoadPointV *ref, const RoadPointV *search)
{
    s16 path = car_path(state);
    f32 best = unk_80123F88;
    f32 x = (f32)ref[point].x;
    f32 y = (f32)ref[point].y;
    f32 z = (f32)ref[point].z;
    s32 start, stop, i;

    (void)selector;
    scan_range(state, path, &start, &stop);
    point = 0;
    for (i = start; i < stop; i++) {
        f32 dx = (f32)search[i].x - x;
        f32 dy = (f32)search[i].y - y;
        f32 dz = (f32)search[i].z - z;
        f32 distance = (dx * dx + dy * dy) + dz * dz;

        if (distance < best) {
            best = distance;
            point = (s16)i;
        }
    }
    for (i = 0; i < state->slot_7C6; i++)
        point = (s16)path_point_next(point, path);
    car_route_marker_init(nat_map_n64(state), point);
}

PPRet pp_thunk_path_nearest_point_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        Car *state = (Car *)nat_map_host(a[0].v.i);
        s16 selector = (s16)a[1].v.i, point = (s16)a[2].v.i;
        s16 path = car_path(state);
        s32 start, stop;
        RoadPointV *search;

        scan_range(state, path, &start, &stop);
        search = nt_get_points_stride(nt_points_addr(routes[nat_idx(path, 6)].points), stop, 8);
        u32 base = selector >= 0 ? nt_word(nat_map_n64(road_graph.branches) + (u32)selector * 16u + 12u) : nat_map_n64(route_pts);
        RoadPointV *ref = nt_get_points(base, (s32)point + 1);

        path_nearest_point_set(state, selector, point, ref, search);
        free(ref);
        free(search);
    }
    return r;
}
const PPPortInfo pp_info_path_nearest_point_set = { "path_nearest_point_set", 0x800C4CF8u, "iii", 'v', 32, pp_thunk_path_nearest_point_set, 'g' };
