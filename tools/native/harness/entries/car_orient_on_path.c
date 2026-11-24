/*
 * car_orient_on_path -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_host.h"
#include "native/nat_track_b6.h"

#define ROAD_LIST_N 256     /* capacity of a road descriptor's point list (the source file's own) */
#define ROUTE_SET_N 1024    /* capacity of a route set's point list (the source file's own) */

#define ROUTE_PTS_N 816     /* capacity of the route block's point list (the source file's own) */

void car_orient_on_path(s32 mode, s32 idx, s32 path, f32 (*m)[3], const RoadPointV *route_pts, const RoadPointV *route_set, const RoadView *road);

static PPRet dc_thunk_car_orient_on_path(const PPArg *a)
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
const PPPortInfo dc_info_car_orient_on_path = { "car_orient_on_path", 0x800C46D0u, "iiii", 'v', 32, dc_thunk_car_orient_on_path, 'g' };