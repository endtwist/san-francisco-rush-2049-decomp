/*
 * path_pos_retreat — moves a track position backward along the road nodes.
 *
 * Takes a node (segment), a distance within it, the amount to go back and two
 * output pointers. A negative segment is a plain lap distance: the amount is
 * subtracted, clamped at 0 or wrapped by the header total (map_net) when it
 * falls below the loop checkpoint's node. Otherwise, if the distance covers
 * the amount it is subtracted in the same node; if not, the function moves to
 * the node's previous node (descriptor +1) with the remainder (the recursion of
 * the original is a loop).
 *
 * The road descriptors are a typed parameter (the registry thunk gathers them from the loaded road).
 *
 * ROM: 0x800D2CDC (240 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b6.h"

void path_pos_retreat(const RoadView *road, s32 segment, s32 distance, s32 amount, s32 *out_segment, s32 *out_distance);

void path_pos_retreat(const RoadView *road, s32 segment, s32 distance, s32 amount, s32 *out_segment, s32 *out_distance)
{
    const Checkpoint *loop = &checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)];

    while (segment >= 0 && distance < amount) {
        const RoadBranchV *b = road_branch(road, segment);

        amount -= distance;
        segment = b->next;
        distance = b->next_pos;
    }
    *out_segment = segment;
    *out_distance = distance - amount;
    if (segment < 0) {
        if (distance < loop->node) {
            if (*out_distance < 0)
                *out_distance = 0;
        } else {
            while (*out_distance < loop->node)
                *out_distance = *out_distance + map_net - loop->node;
        }
    }
}
