/*
 * road_node_walk_check — checks that a chain of road nodes does not loop back.
 *
 * node is a node index and depth the length of the chain so far. It returns 0
 * at once for a negative node, for a node of type 0, or for a node whose next
 * node fails the type test. Otherwise it records the node in the visited list
 * road_walk_nodes[depth] and returns 0 when that node already appears among the
 * first depth entries, 1 when it does not.
 *
 * The road descriptors are a typed parameter (the registry thunk gathers them from the loaded road).
 *
 * ROM: 0x800B98D8 (308 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s32 road_node_walk_check(const RoadView *road, s32 node, s32 depth);

s32 road_node_walk_check(const RoadView *road, s32 node, s32 depth)
{
    s32 i;

    if (node >= 0 && road_branch(road, node)->type != 0) {
        const RoadBranchV *b = road_branch(road, node);

        if ((b->next >= 0 && road_branch(road, b->next)->type == 0) || (b->prev >= 0 && road_branch(road, b->prev)->type == 0))
            return 0;
    }
    road_walk_nodes[nat_idx(depth, 24)] = node;
    for (i = 0; i < depth; i++) {
        if (node == road_walk_nodes[nat_idx(i, 24)])
            return 0;
    }
    return 1;
}

PPRet pp_thunk_road_node_walk_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        nt_road_gather(&road, 0, 256);
        r.i = (u32)road_node_walk_check(&road, (s32)a[0].v.i, (s32)a[1].v.i);
        nt_road_free(&road);
    }
    return r;
}
const PPPortInfo pp_info_road_node_walk_check = { "road_node_walk_check", 0x800B98D8u, "ii", 'i', 32, pp_thunk_road_node_walk_check, 'g' };
