/*
 * nat_road_table.h -- the road graph's branch table and the route point block as native objects, for the thunk of a converted function.
 *
 * road_graph.branches (the 1916 16-byte RoadBranch records, heap_types.spec) and route_pts (816 points of six bytes) are pointer words of
 * the state. Imported from an image they are tokens of the address map: nothing stands behind them until a native object is made at the
 * address (nat_obj_at, the "heap records are made in the thunk" rule of plans/native-conversion.md). A thunk of a function that reads the
 * table through the typed pointers calls these first; the pointer then names the object, and the export maps it back to the same word.
 * In the game the pointers name the typed tables road_data_load decoded (game/audio/road_data_load.c), which it enters in the address map at the
 * blob positions: these calls leave a pointer that names such a table (nat_foreign_host of its address is the pointer) as it is. Any other pointer
 * is the import of the word: a token, or, where the blob lies in an untyped run of the model, a pointer into the run's raw bytes (big-endian words
 * a RoadPoint must not be read from); the object is made for it.
 *
 * The point lists behind RoadBranch.pts are separate heap blocks, so a function that walks one gathers it from the state by its address
 * (nat_thunk_b6.h: nt_get_points); only the two blocks above are objects.
 */
#ifndef NAT_ROAD_TABLE_H
#define NAT_ROAD_TABLE_H
#include "native/types.h"
#include "native/nat.h"

/* the branch table: the decoded table (nat_foreign_host of its address is the pointer itself), else the object at the address the word holds */
static inline RoadBranchTable *nat_road_table(void)
{
    u32 at;

    if (road_graph.branches == NULL)
        return NULL;
    at = nat_map_n64(road_graph.branches);
    if (nat_foreign_host(at) != (void *)road_graph.branches)
        road_graph.branches = (RoadBranchTable *)nat_obj_at(NAT_SID_RoadBranchTable, at);
    return road_graph.branches;
}

/* the route point block, the same way */
static inline RoutePtsBlock *nat_route_pts(void)
{
    u32 at;

    if (route_pts == NULL)
        return NULL;
    at = nat_map_n64(route_pts);
    if (nat_foreign_host(at) != (void *)route_pts)
        route_pts = (RoutePtsBlock *)nat_obj_at(NAT_SID_RoutePtsBlock, at);
    return route_pts;
}

#endif
