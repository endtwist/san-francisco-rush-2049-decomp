/*
 * gate_node_cross_find — finds where a route's points switch side of a section.
 *
 * Arguments: a section of cp_hdr (checkpoint: position x/z, normal x/z, squared radius) and a route index. Returns -1 if the route index is
 * not below road_graph.branch_count. A route of type 2 yields 0 for section 0 and -1 otherwise. For other routes it walks the route's points: among
 * the points within the squared radius of the section it takes the side of each (sign of the dot product with the normal) and returns the
 * index of the first in-range point whose side differs from the first in-range point's, or -1 if none does.
 *
 * The branch records are read in place in the road table road_data_load decodes (a RoadView of road_graph's table). The only caller is
 * gate_cross_indices_update.
 *
 * ROM: 0x800BA46C (432 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b6.h"
#include "native/nat_bounds.h"

s32 gate_node_cross_find(s16 who, s16 route)
{
    RoadView road = road_view();
    const Checkpoint *gate;
    const RoadBranch *r;
    f32 dir[2];
    s16 first = 1;
    s16 prev = 0;
    s16 i;

    if (route >= road_graph.branch_count)
        return -1;
    r = road_branch(&road, route);
    if (r->type == 2)
        return who == 0 ? 0 : -1;
    gate = &NAT_AT(checkpoints, who);   /* after the two early returns: they return for any `who` (the original reads the checkpoint only here) */
    dir[0] = gate->normal[0];
    dir[1] = gate->normal[2];
    for (i = 0; i < (s32)r->num; i++) {
        f32 d[2];
        s16 side;

        d[0] = (f32)(s32)r->pts[i].x - gate->pos[0];
        d[1] = (f32)(s32)r->pts[i].z - gate->pos[2];
        if (d[0] * d[0] + d[1] * d[1] <= (f32)gate->radius2) {
            side = d[0] * dir[0] + d[1] * dir[1] < 0.0f ? -1 : 1;
            if (first) {
                prev = side;
                first = 0;
            } else if (prev != side) {
                return i;
            }
        }
    }
    return -1;
}
