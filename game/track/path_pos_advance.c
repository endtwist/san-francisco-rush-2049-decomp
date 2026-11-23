/*
 * path_pos_advance — moves a track position forward along the road nodes.
 *
 * Takes a mode, a node (segment), a distance within it, the increment and two
 * output pointers. With mode 0 or a negative segment the increment is just
 * added. Mode non-zero then wraps the distance by map_net adjusted by the loop
 * checkpoint's node, mode 0 by the per-path point count. Otherwise, if the
 * distance stays below the node's length it is kept in the same node, else the
 * function recurses into the node's parent with the remainder.
 *
 * The road descriptors are a typed parameter (the registry thunk gathers them from the loaded road).
 *
 * ROM: 0x800D2928 (332 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b6.h"

void path_pos_advance(const RoadView *road, s32 mode, s32 segment, s32 distance, s32 increment, s32 *out_segment, s32 *out_distance);

void path_pos_advance(const RoadView *road, s32 mode, s32 segment, s32 distance, s32 increment, s32 *out_segment, s32 *out_distance)
{
    const Checkpoint *loop = &checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)];

    if (mode == 0 || segment < 0) {
        *out_segment = segment;
        *out_distance = distance + increment;
        if (mode) {
            while (*out_distance >= map_net)
                *out_distance = *out_distance + loop->node - map_net;
        } else {
            while (*out_distance >= route_count(segment))
                *out_distance = cp_first_point(loop, segment) + *out_distance - route_count(segment);
        }
    } else {
        const RoadBranchV *b = road_branch(road, segment);

        if (distance + increment < b->num_points) {
            *out_segment = segment;
            *out_distance = distance + increment;
        } else {
            path_pos_advance(road, mode, b->prev, b->prev_pos, increment - b->num_points + distance, out_segment, out_distance);
        }
    }
}
