/*
 * nat_road_table.h -- the road graph's branch table and the route point block as native objects, for the thunk of a converted function.
 *
 * road_graph.branches (the 1916 16-byte RoadBranch records, heap_types.spec) and route_pts (816 points of six bytes) are pointer words of
 * the state. Imported from an image they are tokens of the address map: nothing stands behind them until a native object is made at the
 * address (nat_obj_at, the "heap records are made in the thunk" rule of plans/native-conversion.md). A thunk of a function that reads the
 * table through the typed pointers calls these first; the pointer then names the object, and the export maps it back to the same word.
 * In the game the pointers name the typed tables road_data_load decoded (game/audio/road_data_load.c): these calls leave a pointer that is no
 * token as it is.
 *
 * The point lists behind RoadBranch.pts are separate heap blocks, so a function that walks one gathers it from the state by its address
 * (nat_thunk_b6.h: nt_get_points); only the two blocks above are objects.
 */
#ifndef NAT_ROAD_TABLE_H
#define NAT_ROAD_TABLE_H
#include "native/types.h"
#include "native/nat.h"

static inline RoadBranchTable *nat_road_table(void)
{
    if (road_graph.branches != NULL && nat_is_token(road_graph.branches))
        road_graph.branches = (RoadBranchTable *)nat_obj_at(NAT_SID_RoadBranchTable, nat_map_n64(road_graph.branches));
    return road_graph.branches;
}

static inline RoutePtsBlock *nat_route_pts(void)
{
    if (route_pts != NULL && nat_is_token(route_pts))
        route_pts = (RoutePtsBlock *)nat_obj_at(NAT_SID_RoutePtsBlock, nat_map_n64(route_pts));
    return route_pts;
}

#endif
