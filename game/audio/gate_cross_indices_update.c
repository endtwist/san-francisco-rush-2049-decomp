/*
 * gate_cross_indices_update — locates checkpoint sections on the road graph.
 *
 * For every section of cp_hdr it fills the 20 crossing index slots (cp_slot) of the checkpoint: slot 0 from gate_road_cross_find, slots 1..4
 * from gate_route_cross_find(section, j - 1) and slots 5.. from gate_node_cross_find(section, route). A negative mode fills all slots, mode 0
 * fills slot 0 and the route slots, and a positive mode fills only that slot.
 *
 * It then stores in each section's seglen the road length to the next section (race_road_length of their nodes; the last section wraps to
 * the loop section). lap1_length becomes the sum of those lengths for the sections before the finish section (cp_hdr.finish_checkpoint, all of
 * them when it is section 0); lap_length the sum from the loop section on.
 *
 * The road tables are read in place: the main road's points (route_pts), the route lists (routes[k].points) and the branch records (a RoadView of
 * road_graph's table, read by gate_node_cross_find).
 *
 * ROM: 0x800BA7C4 (732 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b6.h"
#include "native/nat_track_u6.h"

s16 gate_road_cross_find(const RoadPoint *points, s32 count, s16 gate_index);
s16 gate_route_cross_find(const Checkpoint *gate, const NlRoutePt8 *points, s32 count);
f32 race_road_length(s32 from, s32 to);
s32 gate_node_cross_find(s16 who, s16 route);   /* audio/gate_node_cross_find.c */

/* The crossing of gate `gate` on the main road (-1 if none): the main road is the first map_net points of the point table. */
static s16 road_cross(s16 gate)
{
    return gate_road_cross_find(route_pts->pts, (s32)map_net, gate);
}

/* The crossing of gate `gate` on the route `path` (its route_count(path) points). */
static s16 route_cross(s16 gate, s16 path)
{
    return gate_route_cross_find(&checkpoints[nat_idx(gate, 10)], routes[nat_idx(path, 4)].points, route_count(path));
}

void gate_cross_indices_update(s16 mode)
{
    s32 i, j, k, next, lap1_end;

    for (i = 0; i < cp_hdr.count; i++) {
        if (mode < 0) {
            for (j = 0; j < 20; j++) {
                if (j == 0)
                    *cp_slot(i, j) = road_cross((s16)i);
                else if (j >= 5)
                    *cp_slot(i, j) = (s16)gate_node_cross_find((s16)i, (s16)(j - 5));
                else
                    *cp_slot(i, j) = route_cross((s16)i, (s16)(j - 1));
            }
        } else if (mode == 0) {
            *cp_slot(i, mode) = road_cross((s16)i);
            for (j = 0; j < road_graph.branch_count; j++)
                *cp_slot(i, j + 5) = (s16)gate_node_cross_find((s16)i, (s16)j);
        } else {
            *cp_slot(i, mode) = route_cross((s16)i, (s16)(mode - 1));
        }
    }
    lap1_length = 0.0f;
    lap_length = lap1_length;
    lap1_end = cp_hdr.finish_checkpoint > 0 ? cp_hdr.finish_checkpoint : cp_hdr.count;
    for (k = 0; k < cp_hdr.count; k++) {
        next = (k + 1 == cp_hdr.count) ? cp_hdr.loop_checkpoint : k + 1;
        checkpoints[nat_idx(k, 10)].seglen = race_road_length((s32)checkpoints[k].node, (s32)checkpoints[nat_idx(next, 10)].node);
        if (k < lap1_end)
            lap1_length = lap1_length + checkpoints[k].seglen;
        if (k >= cp_hdr.loop_checkpoint)
            lap_length = lap_length + checkpoints[k].seglen;
    }
}
