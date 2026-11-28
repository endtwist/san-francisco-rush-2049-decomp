/*
 * gate_road_cross_find -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/track_b6.h"
#include "dc_road.h"

s16 gate_road_cross_find(const RoadPoint *points, s32 count, s16 gate_index);

static PPRet dc_thunk_gate_road_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    dc_road_tables_load();
    r.i = (u32)(s32)gate_road_cross_find(route_pts->pts, (s32)map_net, (s16)a[0].v.i);
    return r;
}
const PPPortInfo dc_info_gate_road_cross_find = { "gate_road_cross_find", 0x800BA61Cu, "i", 'i', 16, dc_thunk_gate_road_cross_find, 'g' };