/*
 * road_node_walk_check -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/track_b6.h"
#include "dc_road.h"

s32 road_node_walk_check(const RoadView *road, s32 node, s32 depth);

static PPRet dc_thunk_road_node_walk_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;

        dc_road_tables_load();
        road = road_view();
        r.i = (u32)road_node_walk_check(&road, (s32)a[0].v.i, (s32)a[1].v.i);
    }
    return r;
}
const PPPortInfo dc_info_road_node_walk_check = { "road_node_walk_check", 0x800B98D8u, "ii", 'i', 32, dc_thunk_road_node_walk_check, 'g' };