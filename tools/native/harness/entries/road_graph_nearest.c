/*
 * road_graph_nearest -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/track_b6.h"
#include "dc_road.h"

void road_graph_nearest(const RoadView *road, const RoadPoint *route, s32 skip, s32 at_start, s32 *out_node, const RoadPoint *pos, s32 *out_idx);

static PPRet dc_thunk_road_graph_nearest(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        RoadPoint pos;
        s32 node = (s32)nt_word(a[2].v.i), idx = (s32)nt_word(a[4].v.i);

        dc_road_tables_load();
        road = road_view();
        pos.x = nt_get_s16(a[3].v.i);
        pos.y = nt_get_s16(a[3].v.i + 2);
        pos.z = nt_get_s16(a[3].v.i + 4);
        road_graph_nearest(&road, route_pts->pts, (s32)a[0].v.i, (s32)a[1].v.i, &node, &pos, &idx);
        nt_set_word(a[2].v.i, (u32)node);
        nt_set_word(a[4].v.i, (u32)idx);
    }
    return r;
}
const PPPortInfo dc_info_road_graph_nearest = { "road_graph_nearest", 0x800B9B64u, "iiiii", 'v', 32, dc_thunk_road_graph_nearest, 'g' };