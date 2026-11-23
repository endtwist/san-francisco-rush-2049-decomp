/*
 * road_graph_link_build — links the road-node graph and assigns each node its route section.
 *
 * The road graph at 0x801407F0 has 16-byte nodes (type, next, nextPos, prev,
 * prevPos, section, point count, point list). For each node that is not type 2, the
 * nearest point (among the plain road points and the points of the other nodes,
 * skipping nodes that already link to it) to its first point gives its
 * "next" node and position and the nearest to its last point gives "prev"; type 2
 * nodes get next -1 and prev -1. A second pass then stores in each node's section
 * byte the route section found by following the links (road_node_section_find), or
 * -1.
 * The file carries file-local copies of road_walk_check_local, road_graph_nearest and
 * road_node_section_find.
 *
 * Native: the road descriptors and the route point list are the typed views of nat_track_b6.h (the model has no typed members for the
 * loader-owned arrays; the registry thunk gathers them from the state and writes the links and sections back); the walk record is
 * road_walk_nodes[24], the sections come from checkpoints[] (node) and cp_hdr.count. The two result words of the nearest search are locals
 * (zero at the start of the build: the original left them to whatever the frame held, which a search that finds no point inside the
 * start radius would have stored).
 *
 * ROM: 0x800B9D68 (504 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

void road_graph_link_build(RoadView *road, const RoadPointV *route);

/* road_walk_check_local: rejects dead ends and visited nodes; keeps the walk record */
static s32 road_walk_check_local(const RoadView *road, s32 node, s32 depth)
{
    s32 i;

    if (node >= 0 && road_branch(road, node)->type != 0) {
        s32 next = road_branch(road, node)->next;
        s32 prev = road_branch(road, node)->prev;

        if ((next >= 0 && road_branch(road, next)->type == 0) || (prev >= 0 && road_branch(road, prev)->type == 0))
            return 0;
    }
    road_walk_nodes[NAT_IDX(depth, 24)] = node;
    for (i = 0; i < depth; i++) {
        if (node == road_walk_nodes[i])
            return 0;
    }
    return 1;
}

/* road_graph_nearest: the point nearest to pos among the route points and the points of the other nodes */
static void road_graph_nearest(const RoadView *road, const RoadPointV *route, s32 skip, s32 atStart, s32 *outNode, const RoadPointV *pos,
                               s32 *outIdx)
{
    f32 best;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 d;
    s32 i;
    s32 j;

    best = road_search_max_dist;
    *outNode = -1;
    for (i = 0; i < map_net; i++) {
        dx = (f32)(route[i].x - pos->x);
        dy = (f32)(route[i].y - pos->y);
        dz = (f32)(route[i].z - pos->z);
        d = (dx * dx + dy * dy) + dz * dz;
        if (d < best) {
            best = d;
            *outIdx = i;
        }
    }
    for (j = 0; j < road->count; j++) {
        const RoadBranchV *b = road_branch(road, j);

        if (j == skip)
            continue;
        if (atStart && j < skip && b->next == skip && b->next_pos == 0)
            continue;
        if (!atStart && j < skip && b->prev == skip && b->prev_pos + 1 == road_branch(road, skip)->num_points)
            continue;
        for (i = 0; i < b->num_points; i++) {
            dx = (f32)(b->points[i].x - pos->x);
            dy = (f32)(b->points[i].y - pos->y);
            dz = (f32)(b->points[i].z - pos->z);
            d = (dx * dx + dy * dy) + dz * dz;
            if (d < best) {
                *outIdx = i;
                *outNode = j;
                best = d;
            }
        }
    }
}

/* the halfword `node` of a checkpoint's per-path array at +0x2C (second_point[node]): five members of Checkpoint, then index (+0x36), then the
 * cells of checkpoint_cells_tail (+0x38 ..); the original indexed past the named ones, node is at most 9 */
static s16 cp_second(s32 i, s32 node)
{
    const Checkpoint *c = &checkpoints[NAT_IDX(i, 10)];

    if (node >= 0 && node <= 4)
        return cp_second_point(c, node);
    if (node == 5)
        return c->index;
    return checkpoint_cells_tail[i].cell[NAT_IDX(node - 6, 4)];
}

/* road_node_section_find: the section that holds a position along a node (follows the node's next link); 1 when one was stored */
static s32 road_node_section_find(const RoadView *road, s32 node, s32 pos, s32 *out, s32 depth)
{
    s32 i;
    s16 best;

    if (!road_walk_check_local(road, node, depth))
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
        s16 start = cp_second(i, node);

        if (start >= 0 && (best < 0 || best < start) && pos >= start) {
            *out = i;
            best = start;
        }
    }
    if (best >= 0)
        return 1;
    return road_node_section_find(road, road_branch(road, node)->next, road_branch(road, node)->next_pos, out, depth + 1);
}

/* road_graph_link_build @ 0x800B9D68 */
void road_graph_link_build(RoadView *road, const RoadPointV *route)
{
    s32 i;
    s32 node = 0;     /* the frame's +4 and +8 words */
    s32 idx = 0;
    s32 sect = 0;     /* +0 */

    for (i = 0; i < road->count; i++) {
        RoadBranchV *b = &road->branch[i];

        if (b->type == 2) {
            b->next = -1;
            b->next_pos = 0;
            b->prev = -1;
            b->prev_pos = 1;
        } else {
            road_graph_nearest(road, route, i, 1, &node, &b->points[0], &idx);
            b->next = (s8)node;
            b->next_pos = (u16)idx;
            road_graph_nearest(road, route, i, 0, &node, &b->points[b->num_points - 1], &idx);
            b->prev = (s8)node;
            b->prev_pos = (u16)idx;
        }
    }
    for (i = 0; i < road->count; i++) {
        RoadBranchV *b = &road->branch[i];

        if (b->type == 2)
            b->section = -1;
        else if (!road_node_section_find(road, i, 0, &sect, 0))
            b->section = -1;
        else
            b->section = (s8)sect;
    }
}

PPRet pp_thunk_road_graph_link_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        RoadPointV *route = nt_get_points(nt_word(0x801407F4u), map_net)   /* the word holds an unaligned N64 address: read as the word */;
        u32 base = nat_map_n64(road_graph.branches);
        s32 i;

        nt_road_gather(&road, 1, road_graph.branch_count);
        road_graph_link_build(&road, route);
        for (i = 0; i < road.count; i++) {
            const RoadBranchV *b = &road.branch[i];

            nt_put_u8(base + 16u * (u32)i + 1, (u8)b->next);
            nt_put_s16(base + 16u * (u32)i + 2, (s16)b->next_pos);
            nt_put_u8(base + 16u * (u32)i + 4, (u8)b->prev);
            nt_put_s16(base + 16u * (u32)i + 6, (s16)b->prev_pos);
            nt_put_u8(base + 16u * (u32)i + 8, (u8)b->section);
        }
        nt_road_free(&road);
        free(route);
    }
    return r;
}
const PPPortInfo pp_info_road_graph_link_build = { "road_graph_link_build", 0x800B9D68u, "", 'v', 32, pp_thunk_road_graph_link_build, 'g' };
