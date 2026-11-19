/*
 * path_walk_prev — walks backward along the road nodes, summing the distance.
 *
 * Starting at node with position pos, it adds the distance to the start of each
 * node (the node's point count at descriptor +10 minus pos) to *dist and moves
 * to the previous node (descriptor +4, position +6). It stops, storing the node
 * and position in *out_node and *out_pos and returning 1, at a negative node or,
 * when stop_at_typed is set, at a node whose type is not 0. It returns 0 when
 * road_node_walk_check reports a loop. depth counts the nodes walked; *dist is
 * set to 0 on the first call. The recursion of the original is a loop; the
 * visited-node check is the shared road_node_walk_check.
 *
 * The road descriptors are a typed parameter (the registry thunk gathers them from the loaded road).
 *
 * ROM: 0x800D2E94 (276 bytes)  path_walk_prev
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s32 path_walk_prev(const RoadView *road, s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 *dist, s32 stop_at_typed, s32 depth);

s32 path_walk_prev(const RoadView *road, s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 *dist, s32 stop_at_typed, s32 depth)
{
    for (;; depth++) {
        const RoadBranchV *b;

        if (!road_node_walk_check(road, node, depth))
            return 0;
        if (depth == 0)
            *dist = 0;
        if (node < 0 || (stop_at_typed && road_branch(road, node)->type != 0)) {
            *out_node = node;
            *out_pos = pos;
            return 1;
        }
        b = road_branch(road, node);
        *dist += b->num_points - pos;
        pos = b->prev_pos;
        node = b->prev;
    }
}

PPRet pp_thunk_path_walk_prev(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        s32 out_node = (s32)nt_word(a[2].v.i), out_pos = (s32)nt_word(a[3].v.i), dist = (s32)nt_word(a[4].v.i);
        nt_road_gather(&road, 0, 256);
        r.i = (u32)path_walk_prev(&road, (s32)a[0].v.i, (s32)a[1].v.i, &out_node, &out_pos, &dist, (s32)a[5].v.i, (s32)a[6].v.i);
        nt_road_free(&road);
        nt_set_word(a[2].v.i, (u32)out_node);
        nt_set_word(a[3].v.i, (u32)out_pos);
        nt_set_word(a[4].v.i, (u32)dist);
    }
    return r;
}
const PPPortInfo pp_info_path_walk_prev = { "path_walk_prev", 0x800D2E94u, "iiiiiii", 'i', 32, pp_thunk_path_walk_prev, 'g' };
