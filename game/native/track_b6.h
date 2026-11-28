/*
 * track_b6.h -- typed views of the track data that conversion batch B6 (round 1) reads.
 *
 * The road tables are the typed tables road_data_load decodes from the track blob (below): the functions read them in place, by index, bounded by
 * the counts of the data (the branch count, a branch's point count, the vertex count, a route's point count).
 *
 * Checkpoint views: first_point[4] at N64 +0x24 and the section windows at +0x2C are scalar members in the model (element 0 is named, the others are
 * the rest arrays, index and checkpoint_cells_tail); cp_first_point / cp_second_point / cp_node_window name the element and bound the index.
 */
#ifndef NATIVE_TRACK_B6_H
#define NATIVE_TRACK_B6_H
#include <stddef.h>
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/loaders/nl_gen.h"
#include "native/array_bounds.h"

/* The road tables road_data_load decodes (game/audio/road_data_load.c), read in place: the branch records road_graph.branches->b
 * (road_graph.branch_count of them, each with the run of its points), the point table route_pts->pts (track_state_block.vertex_count points: the
 * main road, then the branch runs) and the four route lists routes[k].points (route_count(k) points each). A function that walks the branches
 * takes them as a RoadView: the branch records and their count. The loops run to those counts, as the original's do; an index the original
 * takes from the data without reading a count (a node, a point of a run or a list) is bounded by the capacity of the table it reads. */
#define ROAD_TABLE_BRANCHES ((u32)(sizeof ((RoadBranchTable *)0)->b / sizeof ((RoadBranchTable *)0)->b[0]))   /* the branch records road_data_load holds */
#define ROAD_TABLE_POINTS ((u32)(sizeof ((RoutePtsBlock *)0)->pts / sizeof ((RoutePtsBlock *)0)->pts[0]))     /* the points of the point table */
#define ROUTE_LIST_POINTS 2048u   /* the points a route list holds (the longest list of the route resources has 1400) */
typedef struct RoadView {
    s32 count;
    RoadBranch *branch;
} RoadView;

/* the branch records of road_graph as a view */
static inline RoadView road_view(void)
{
    RoadView v;

    v.count = road_graph.branch_count;
    v.branch = road_graph.branches != NULL ? road_graph.branches->b : NULL;
    return v;
}

static inline const RoadBranch *road_branch(const RoadView *v, s32 i)
{
    return &ARRAY_AT_RUN(v->branch, ROAD_TABLE_BRANCHES, i);
}

/* point `i` of a branch's run (the runs lie in the point table, one after the other: a point past the run is a point of the next; the index
 * is at most the table's capacity) */
static inline const RoadPoint *branch_point(const RoadBranch *b, s32 i)
{
    return &ARRAY_AT_RUN(b->pts, ROAD_TABLE_POINTS, i);
}

/* point `i` of the point table */
static inline const RoadPoint *road_point(s32 i)
{
    return &ARRAY_AT(route_pts->pts, i);
}

static inline s16 cp_first_point(const Checkpoint *c, s32 path)
{
    switch (path) {
    case 0: return c->first_point;
    case 1: case 2: case 3: return c->first_point_alt[path - 1];
    }
    __builtin_trap();
}

static inline s16 cp_second_point(const Checkpoint *c, s32 path)
{
    if (path == 0)
        return c->second_point;
    if (path >= 1 && path <= 4)
        return c->second_point_rest[path - 1];
    __builtin_trap();
}

/* the point count of route set `set` (a u16 at the start of the 8-byte entry: the high half of the model's u32) */
static inline s32 route_count(s32 set)
{
    return (u16)(routes[array_idx(set, 6)].numPoints >> 16);
}

/* point `i` of route list `set` as the original reads it, also past the list's count (game/audio/road_data_load.c) */
const NlRoutePt8 *route_list_point(s32 set, s32 i);

/* The section window halfword of checkpoint row `i` for road branch `node` (N64 +0x2C + 2 * node of the row: second_point, second_point_rest[0..3],
 * index, then the nine cells of checkpoint_cells_tail; gate_table_load fills the fifteen). */
_Static_assert(offsetof(Checkpoint, index) == offsetof(Checkpoint, second_point_rest) + 4 * sizeof(s16) && offsetof(Checkpoint, second_point_rest) == offsetof(Checkpoint, second_point) + sizeof(s16),
               "the section window halfwords of a checkpoint row are not consecutive");
static inline s16 cp_node_window(s32 i, s32 node)
{
    const Checkpoint *c = &ARRAY_AT(checkpoints, i);

    switch (array_idx(node, 15)) {
    case 0: return c->second_point;
    case 1: case 2: case 3: case 4: return c->second_point_rest[node - 1];
    case 5: return c->index;
    }
    return ARRAY_AT(checkpoint_cells_tail, i).cell[node - 6];
}

/* game/track/road_node_walk_check.c */
s32 road_node_walk_check(const RoadView *road, s32 node, s32 depth);

#endif
