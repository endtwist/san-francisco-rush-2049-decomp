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
#include "native/types.h"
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
