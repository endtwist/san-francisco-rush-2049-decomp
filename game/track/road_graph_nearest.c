/*
 * road_graph_nearest — finds the road point nearest to a position.
 *
 * Searches the main point list of the road header (map_net s16 points) and then
 * the point list of every road descriptor except "skip" (and, depending on
 * at_start, the neighbours that continue into it) for the point with the
 * smallest squared distance to pos. The point index goes to *out_idx and the
 * descriptor index to *out_node (-1 when the best point is in the main list).
 *
 * The road descriptors and the main point list are typed parameters (the registry thunk gathers them from the loaded road).
 *
 * ROM: 0x800B9B64 (516 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

void road_graph_nearest(const RoadView *road, const RoadPointV *route, s32 skip, s32 at_start, s32 *out_node, const RoadPointV *pos, s32 *out_idx);

void road_graph_nearest(const RoadView *road, const RoadPointV *route, s32 skip, s32 at_start, s32 *out_node, const RoadPointV *pos, s32 *out_idx)
{
    f32 best = road_search_max_dist;
    s32 i, j;

    *out_node = -1;
    for (i = 0; i < map_net; i++) {
        f32 dx = (f32)(route[i].x - pos->x);
        f32 dy = (f32)(route[i].y - pos->y);
        f32 dz = (f32)(route[i].z - pos->z);
        f32 d = (dx * dx + dy * dy) + dz * dz;

        if (d < best) {
            best = d;
            *out_idx = i;
        }
    }
    for (j = 0; j < road->count; j++) {
        const RoadBranchV *b = road_branch(road, j);

        if (j == skip)
            continue;
        if (at_start && j < skip && b->next == skip && b->next_pos == 0)
            continue;
        if (!at_start && j < skip && b->prev == skip && b->prev_pos + 1 == road_branch(road, skip)->num_points)
            continue;
        for (i = 0; i < b->num_points; i++) {
            f32 dx = (f32)(b->points[i].x - pos->x);
            f32 dy = (f32)(b->points[i].y - pos->y);
            f32 dz = (f32)(b->points[i].z - pos->z);
            f32 d = (dx * dx + dy * dy) + dz * dz;

            if (d < best) {
                *out_idx = i;
                *out_node = j;
                best = d;
            }
        }
    }
}

PPRet pp_thunk_road_graph_nearest(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        RoadPointV pos;
        RoadPointV *route = nt_get_points(route_pts ? nat_map_n64(route_pts) : 0, map_net);
        s32 node = (s32)nt_word(a[2].v.i), idx = (s32)nt_word(a[4].v.i);

        nt_road_gather(&road, 1, road_graph.branch_count);
        pos.x = nt_get_s16(a[3].v.i);
        pos.y = nt_get_s16(a[3].v.i + 2);
        pos.z = nt_get_s16(a[3].v.i + 4);
        road_graph_nearest(&road, route, (s32)a[0].v.i, (s32)a[1].v.i, &node, &pos, &idx);
        nt_set_word(a[2].v.i, (u32)node);
        nt_set_word(a[4].v.i, (u32)idx);
        nt_road_free(&road);
        free(route);
    }
    return r;
}
const PPPortInfo pp_info_road_graph_nearest = { "road_graph_nearest", 0x800B9B64u, "iiiii", 'v', 32, pp_thunk_road_graph_nearest, 'g' };
