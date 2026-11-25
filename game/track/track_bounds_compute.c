/*
 * track_bounds_compute — computes the bounding box of the track vertices.
 *
 * Sets the minimum (s16 x, y, z) to 32767 and the maximum to -32767, then folds in every vertex of the
 * track's vertex array that is eligible: its index is below the vertex selection's primary count (map_net),
 * or it lies in one of the road descriptors' point ranges whose kind is 1. A descriptor's range is `count`
 * vertices from its `points`, which names a place in the vertex array.
 *
 * The vertex array is track_vertex_table (road_data_load's point table, three s16 per point) and the descriptors are the branch records of
 * road_graph (road_view), whose runs are places in that array: vertex i is in a run when its first halfword lies within the run's `num` points.
 * The bounds go into the model's members: the minimum in map_min (x), track_bounds.min_y and map_min_z (z), the maximum in map_max (x),
 * track_bounds.max_y and map_z_bounds.map_max_z (z).
 *
 * ROM: 0x800B9740 (408 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b6.h"

void track_bounds_compute(void);

/* vertex i lies in the run of a descriptor of kind 1 */
static int in_kind1_run(const RoadView *road, s32 i)
{
    s32 j;

    for (j = 0; j < road->count; j++) {
        const RoadBranch *b = road_branch(road, j);
        s32 first = (s32)(&b->pts[0].x - track_vertex_table);   /* the run's first halfword in the vertex array */

        if (3 * i >= first && 3 * i < first + 3 * b->num && b->type == 1)
            return 1;
    }
    return 0;
}

void track_bounds_compute(void)
{
    RoadView road = road_view();
    s16 bounds_min[3], bounds_max[3];
    s32 i, axis;

    for (axis = 0; axis < 3; axis++) {
        bounds_min[axis] = 32767;
        bounds_max[axis] = -32767;
    }
    for (i = 0; i < (s32)track_state_block.vertex_count; i++) {
        if (!(i < map_net || in_kind1_run(&road, i)))
            continue;
        for (axis = 0; axis < 3; axis++) {
            s16 v = track_vertex_table[nat_idx(3 * i + axis, 3u * ROAD_TABLE_POINTS)];

            bounds_min[axis] = bounds_min[axis] < v ? bounds_min[axis] : v;
            bounds_max[axis] = v < bounds_max[axis] ? bounds_max[axis] : v;
        }
    }
    map_min = bounds_min[0];
    track_bounds.min_y = bounds_min[1];
    map_min_z = bounds_min[2];
    map_max = bounds_max[0];
    track_bounds.max_y = bounds_max[1];
    map_z_bounds.map_max_z = bounds_max[2];
}
