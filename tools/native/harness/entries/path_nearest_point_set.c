/*
 * path_nearest_point_set -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

static void scan_range(const Car *state, s16 path, s32 *start, s32 *stop)
{
    if (state->next_cp < state->last_cp)
        *stop = route_count(path);
    else
        *stop = cp_first_point(&checkpoints[nat_idx(state->next_cp, 10)], path);
    *start = cp_first_point(&checkpoints[nat_idx(state->last_cp, 10)], path);
}
     /* the source file's own */

static s16 car_path(const Car *state)     /* the source file's own */
{
    return (s16)(game_car[nat_idx(state->slot, 6)].route >> 16);
}

void path_nearest_point_set(Car *state, s16 selector, s16 point, const RoadPointV *ref, const RoadPointV *search);

static PPRet dc_thunk_path_nearest_point_set(const PPArg *a)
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
const PPPortInfo dc_info_path_nearest_point_set = { "path_nearest_point_set", 0x800C4CF8u, "iii", 'v', 32, dc_thunk_path_nearest_point_set, 'g' };