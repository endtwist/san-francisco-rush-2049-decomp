/*
 * gate_cross_indices_update — locates checkpoint sections on the road graph.
 *
 * For every section of cp_hdr (80-byte records) it fills the 20 s16 index slots
 * at +46 with crossing indices: slot 0 from gate_road_cross_find, slots 1..4
 * from gate_route_cross_find(section, j - 1) and slots 5.. from
 * gate_node_cross_find(section, route). A negative mode fills all slots, mode 0
 * fills slot 0 and the route slots, and a positive mode fills only that slot.
 *
 * It then stores in +88 of each section the road length to the next section
 * (race_road_length of their slot-0 indices; the last section wraps to the
 * first). lap1_length becomes the sum of those lengths for the sections
 * before the header's finish section (+4); lap_length the sum from the loop
 * section (+2) on. Nothing here concerns audio mixing.
 *
 * gate_node_cross_find (static copy) is described in its own file.
 *
 * ROM: 0x800BA7C4 (732 bytes)
 * ROM: 0x800BA46C (432 bytes)  gate_node_cross_find
 * Native: the checkpoints are the typed records (the crossing slots through cp_slot); the road descriptors and their point lists are a
 * typed parameter (the registry thunk gathers them from the loaded road). The three finders and race_road_length are called directly.
 */
#include <stdlib.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"
#include "native/nat_road_table.h"
#include "native/nat_track_u6.h"

s16 gate_road_cross_find(const RoadPointV *points, s32 count, s16 gate_index);
s16 gate_route_cross_find(const Checkpoint *gate, const RoadPointV *points, s32 count);
f32 race_road_length(s32 from, s32 to);

void pp_gate_cross_indices_update(s16 mode);

/* The crossing of gate `gate` on the main road (-1 if none): the points of the road are the typed point block of the loaded track (route_pts, 816 points). */
static s16 road_cross(s16 gate)
{
    s32 count = (s32)map_net;
    const RoutePtsBlock *block = nat_route_pts();
    RoadPointV *pts = (RoadPointV *)calloc((size_t)(count > 0 ? count : 1), sizeof *pts);
    s16 found;
    s32 i;

    for (i = 0; block != NULL && i < count; i++) {
        const RoadPoint *p = &block->pts[nat_idx(i, 816)];

        pts[i].x = p->x;
        pts[i].y = p->y;
        pts[i].z = p->z;
    }
    found = gate_road_cross_find(pts, count, gate);
    free(pts);
    return found;
}

/* The crossing of gate `gate` on the route `path` (the points are 8-byte records of the route). */
static s16 route_cross(s16 gate, s16 path)
{
    s32 count = route_count(path);
    RoadPointV *pts = nt_get_points_stride(nt_points_addr(routes[nat_idx(path, 4)].points), count, 8);
    s16 found = gate_route_cross_find(&checkpoints[nat_idx(gate, 10)], pts, count);

    free(pts);
    return found;
}

/* The point of the route `route` of the road where it crosses gate `who`; -1 if it does not (a route of type 2 only crosses gate 0 at 0). */
static s32 gate_node_cross_find(const RoadView *road, s16 who, s16 route)
{
    const Checkpoint *gate = &checkpoints[nat_idx(who, 10)];
    const RoadBranchV *r;
    f32 dir[2];
    s16 first = 1;
    s16 prev = 0;
    s16 i;

    if (route >= road_graph.branch_count)
        return -1;
    r = road_branch(road, route);
    if (r->type == 2)
        return who == 0 ? 0 : -1;
    dir[0] = gate->normal_C[0];
    dir[1] = gate->normal_C[2];
    for (i = 0; i < (s32)r->num_points; i++) {
        f32 d[2];
        s16 side;

        d[0] = (f32)(s32)r->points[i].x - gate->pos_0[0];
        d[1] = (f32)(s32)r->points[i].z - gate->pos_0[2];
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

void pp_gate_cross_indices_update(s16 mode)
{
    RoadView roadv;
    const RoadView *road = &roadv;
    s32 i, j, k, next, done;

    nt_road_gather(&roadv, 1, road_graph.branch_count);

    for (i = 0; i < cp_hdr.count; i++) {
        if (mode < 0) {
            for (j = 0; j < 20; j++) {
                if (j == 0)
                    *cp_slot(i, j) = road_cross((s16)i);
                else if (j >= 5)
                    *cp_slot(i, j) = (s16)gate_node_cross_find(road, (s16)i, (s16)(j - 5));
                else
                    *cp_slot(i, j) = route_cross((s16)i, (s16)(j - 1));
            }
        } else if (mode == 0) {
            *cp_slot(i, mode) = road_cross((s16)i);
            for (j = 0; j < road_graph.branch_count; j++)
                *cp_slot(i, j + 5) = (s16)gate_node_cross_find(road, (s16)i, (s16)j);
        } else {
            *cp_slot(i, mode) = route_cross((s16)i, (s16)(mode - 1));
        }
    }
    lap1_length = 0.0f;
    lap_length = lap1_length;
    done = 0;
    for (k = 0; k < cp_hdr.count; k++) {
        next = (k + 1 == cp_hdr.count) ? cp_hdr.loop_checkpoint : k + 1;
        checkpoints[nat_idx(k, 10)].seglen = race_road_length((s32)checkpoints[k].node, (s32)checkpoints[nat_idx(next, 10)].node);
        if (k > 0 && k == cp_hdr.finish_checkpoint)
            done = 1;
        if (!done)
            lap1_length = lap1_length + checkpoints[k].seglen;
        if (k >= cp_hdr.loop_checkpoint)
            lap_length = lap_length + checkpoints[k].seglen;
    }
    nt_road_free(&roadv);
}

PPRet pp_thunk_gate_cross_indices_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gate_cross_indices_update((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_gate_cross_indices_update = { "gate_cross_indices_update", 0x800BA7C4u, "i", 'v', 32, pp_thunk_gate_cross_indices_update, 'g' };
