/*
 * road_table.h -- the road graph's branch table and the route point block.
 *
 * road_graph.branches (the 1916 16-byte RoadBranch records, heap_types.spec) and route_pts (816 points of six bytes) name the typed tables that
 * road_data_load decodes (game/audio/road_data_load.c). The point runs behind RoadBranch.pts lie in the point table route_pts names (RoutePtsBlock).
 */
#ifndef NATIVE_ROAD_TABLE_H
#define NATIVE_ROAD_TABLE_H
#include "native/types.h"

/* the branch table (NULL: no road loaded) */
static inline RoadBranchTable *road_table(void)
{
    return road_graph.branches;
}

/* the route point block (NULL: no road loaded) */
static inline RoutePtsBlock *route_pts_block(void)
{
    return route_pts;
}

#endif
