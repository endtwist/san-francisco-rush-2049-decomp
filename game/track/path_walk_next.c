/*
 * path_walk_next — walks forward along the road nodes, summing the distance.
 *
 * Starting at node with position pos, it adds pos to *dist and moves to the
 * next node (descriptor +1, position +2) until the node is negative, where it
 * stores pos in *out_node and returns 1. It returns 0 when road_node_walk_check
 * reports a loop. depth counts the nodes walked; *dist is set to 0 on the
 * first call. The recursion of the original is a loop; the visited-node check
 * is the shared road_node_walk_check.
 *
 * The road descriptors are a typed parameter (the registry thunk gathers them from the loaded road).
 *
 * ROM: 0x800D2DCC (200 bytes)  path_walk_next
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s32 path_walk_next(const RoadView *road, s32 node, s32 pos, s32 *out_node, s32 *dist, s32 depth);

s32 path_walk_next(const RoadView *road, s32 node, s32 pos, s32 *out_node, s32 *dist, s32 depth)
{
    for (;; depth++) {
        const RoadBranchV *b;

        if (!road_node_walk_check(road, node, depth))
            return 0;
        if (depth == 0)
            *dist = 0;
        if (node < 0) {
            *out_node = pos;
            return 1;
        }
        *dist += pos;
        b = road_branch(road, node);
        pos = b->next_pos;
        node = b->next;
    }
}

PPRet pp_thunk_path_walk_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        s32 out_node = (s32)nt_word(a[2].v.i), dist = (s32)nt_word(a[3].v.i);
        nt_road_gather(&road, 0, 256);
        r.i = (u32)path_walk_next(&road, (s32)a[0].v.i, (s32)a[1].v.i, &out_node, &dist, (s32)a[4].v.i);
        nt_road_free(&road);
        nt_set_word(a[2].v.i, (u32)out_node);
        nt_set_word(a[3].v.i, (u32)dist);
    }
    return r;
}
const PPPortInfo pp_info_path_walk_next = { "path_walk_next", 0x800D2DCCu, "iiiii", 'i', 32, pp_thunk_path_walk_next, 'g' };
