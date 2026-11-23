/*
 * road_node_section_find — finds the route section that contains a position along a road node.
 *
 * Takes a node, a position along it, an output index and a recursion depth. A
 * walk guard (road_node_walk_check) rejects dead-end or already visited nodes. For
 * node -1 it returns the section whose start is the last one not past the
 * position. Otherwise it takes the section with the greatest start offset for
 * this node not past the position, and if none exists follows the node's "next"
 * link (and its position) one level deeper. Returns 1 when a section was stored.
 * Nothing is clamped.
 *
 * Native: the graph is road_graph (branch_count and the RoadBranchTable the word at +4 points at, spec: 1916 branches of 16 bytes), the walk
 * record road_walk_nodes[24], the checkpoints checkpoints[] (node, second_point) and cp_hdr.count; the section result goes through the
 * caller's pointer. No session reaches the function (the graph code uses its own file-local copy): never called.
 *
 * ROM: 0x800B9A0C (344 bytes)  road_node_section_find
 * ROM: 0x800B98D8 (308 bytes)  road_node_walk_check
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_road_table.h"

static s32 road_node_walk_check(s32 node, s32 depth);
s32 road_node_section_find(s32 node, s32 pos, s32 *out, s32 depth);

/* the fields of branch `node` of the road graph's table (16 bytes each; multi-byte fields big endian as in the table's bytes) */
static const RoadBranch *branch(s32 node)
{
    return &road_graph.branches->b[NAT_IDX(node, 1916)];
}

/* road_node_walk_check @ 0x800B98D8 */
static s32 road_node_walk_check(s32 node, s32 depth)
{
    s32 i;

    if (node >= 0 && branch(node)->type != 0) {
        s32 next = branch(node)->next;
        s32 prev = branch(node)->prev;

        if ((next >= 0 && branch(next)->type == 0) || (prev >= 0 && branch(prev)->type == 0))
            return 0;
    }
    road_walk_nodes[NAT_IDX(depth, 24)] = node;
    for (i = 0; i < depth; i++) {
        if (node == road_walk_nodes[i])
            return 0;
    }
    return 1;
}

/* road_node_section_find @ 0x800B9A0C */
s32 road_node_section_find(s32 node, s32 pos, s32 *out, s32 depth)
{
    s32 i;
    s16 best;

    if (!road_node_walk_check(node, depth))
        return 0;
    if (node < 0) {
        for (i = 1; i < cp_hdr.count; i++) {
            if (pos < checkpoints[NAT_IDX(i, 10)].node)
                break;
        }
        *out = i - 1;
        return 1;
    }
    best = -1;
    for (i = 0; i < cp_hdr.count; i++) {
        s16 start = checkpoints[NAT_IDX(i, 10)].second_point;

        if (start >= 0 && (best < 0 || best < start) && pos >= start) {
            *out = i;
            best = start;
        }
    }
    if (best >= 0)
        return 1;
    return road_node_section_find(branch(node)->next, branch(node)->next_pos, out, depth + 1);
}

PPRet pp_thunk_road_node_section_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    nat_road_table();
    r.i = (u32)road_node_section_find((s32)a[0].v.i, (s32)a[1].v.i, (s32 *)nat_ptr(a[2].v.i), (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_road_node_section_find = { "road_node_section_find", 0x800B9A0Cu, "iiii", 'i', 32, pp_thunk_road_node_section_find, 'g' };
