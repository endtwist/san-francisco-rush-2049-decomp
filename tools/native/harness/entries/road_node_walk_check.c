/*
 * road_node_walk_check -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s32 road_node_walk_check(const RoadView *road, s32 node, s32 depth);

static PPRet dc_thunk_road_node_walk_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        nt_road_gather(&road, 0, 256);
        r.i = (u32)road_node_walk_check(&road, (s32)a[0].v.i, (s32)a[1].v.i);
        nt_road_free(&road);
    }
    return r;
}
const PPPortInfo dc_info_road_node_walk_check = { "road_node_walk_check", 0x800B98D8u, "ii", 'i', 32, dc_thunk_road_node_walk_check, 'g' };