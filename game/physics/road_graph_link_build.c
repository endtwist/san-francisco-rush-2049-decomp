/*
 * road_graph_link_build -- links the road-node graph and assigns each node its route section.
 *
 * The road graph has 16-byte nodes (type, next, nextPos, prev, prevPos, section, point count, point list). For each node that is not type 2, the
 * nearest point (among the plain road points and the points of the other nodes, skipping nodes that already link to it) to its first point gives its
 * "next" node and position and the nearest to its last point gives "prev"; type 2 nodes get next -1 and prev -1. A second pass then stores in each
 * node's section byte the route section found by following the links (road_node_section_find), or -1.
 * The nearest-point search (road_graph_nearest) and the section search (road_node_section_find, with its walk check road_node_walk_check) are
 * the functions of track/, called directly as the original calls them.
 *
 * The road descriptors and the route point list are the typed views of nat_track_b6.h (the model has no typed members for the loader-owned arrays);
 * the walk record is road_walk_nodes[24], the sections come from checkpoints[] (node) and cp_hdr.count. The two result words of the nearest search
 * are locals, zero at the start of the build.
 *
 * ROM: 0x800B9D68
 */
#include "native/nat_track_b6.h"

void road_graph_link_build(RoadView *road, const RoadPoint *route);
void road_graph_nearest(const RoadView *road, const RoadPoint *route, s32 skip, s32 at_start, s32 *out_node, const RoadPoint *pos, s32 *out_idx);
s32 road_node_section_find(const RoadView *road, s32 node, s32 pos, s32 *out, s32 depth);

void road_graph_link_build(RoadView *road, const RoadPoint *route)
{
    s32 i;
    s32 node = 0;     /* the nearest node found for a point */
    s32 idx = 0;      /* its position */
    s32 sect = 0;     /* the section found for a node */

    for (i = 0; i < road->count; i++) {
        RoadBranch *b = &road->branch[i];

        if (b->type == 2) {
            b->next = -1;
            b->next_pos = 0;
            b->prev = -1;
            b->prev_pos = 1;
        } else {
            road_graph_nearest(road, route, i, 1, &node, &b->pts[0], &idx);
            b->next = (s8)node;
            b->next_pos = (u16)idx;
            road_graph_nearest(road, route, i, 0, &node, &b->pts[b->num - 1], &idx);
            b->prev = (s8)node;
            b->prev_pos = (u16)idx;
        }
    }
    for (i = 0; i < road->count; i++) {
        RoadBranch *b = &road->branch[i];

        if (b->type == 2)
            b->section = -1;
        else if (!road_node_section_find(road, i, 0, &sect, 0))
            b->section = -1;
        else
            b->section = (s8)sect;
    }
}
