/*
 * road_node_section_find — the route section that holds a position along a road node.
 *
 * Follows the walk of road nodes from `node` (road_node_walk_check rejects a dead end or a node already on the walk, and records the node at
 * road_walk_nodes[depth]). Node -1 is the main road: the section is the last checkpoint whose node position is not past pos. For a branch node the
 * section is the checkpoint whose section window for that node (the node's halfword of the checkpoint row) is the greatest start not past pos; a
 * negative start is no window. A node with no window at pos follows its next link one level down. Stores the section in *out and returns 1, or
 * returns 0 when the walk ends without one. road_graph_link_build calls it for every node when it links the graph.
 *
 * ROM: 0x800B9A0C (344 bytes)  road_node_section_find
 * Native: the road descriptors are a typed RoadView, the checkpoint rows checkpoints[] with their tail cells, the section count cp_hdr.count.
 */
#include "native/types.h"
#include "native/nat_idx.h"
#include "native/nat_track_b6.h"
#include "native/nat_bounds.h"

s32 road_node_section_find(const RoadView *road, s32 node, s32 pos, s32 *out, s32 depth);

/* the halfword `node` of a checkpoint's section windows: five members of Checkpoint, then index, then the cells of checkpoint_cells_tail; node is
 * at most 9 */
static s16 section_window(s32 checkpoint, s32 node)
{
    const Checkpoint *c = &NAT_AT(checkpoints, checkpoint);

    if (node >= 0 && node <= 4)
        return cp_second_point(c, node);
    if (node == 5)
        return c->index;
    return checkpoint_cells_tail[checkpoint].cell[NAT_IDX(node - 6, 4)];
}

s32 road_node_section_find(const RoadView *road, s32 node, s32 pos, s32 *out, s32 depth)
{
    s32 i;
    s16 best;

    if (!road_node_walk_check(road, node, depth))
        return 0;
    if (node < 0) {
        for (i = 1; i < cp_hdr.count; i++) {
            if (pos < NAT_AT(checkpoints, i).node)
                break;
        }
        *out = i - 1;
        return 1;
    }
    best = -1;
    for (i = 0; i < cp_hdr.count; i++) {
        s16 start = section_window(i, node);

        if (start >= 0 && (best < 0 || best < start) && pos >= start) {
            *out = i;
            best = start;
        }
    }
    if (best >= 0)
        return 1;
    return road_node_section_find(road, road_branch(road, node)->next, road_branch(road, node)->next_pos, out, depth + 1);
}
