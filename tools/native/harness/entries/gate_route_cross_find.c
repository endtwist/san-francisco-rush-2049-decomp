/*
 * gate_route_cross_find -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/track_b6.h"
#include "dc_road.h"

s16 gate_route_cross_find(const Checkpoint *gate, const NlRoutePt8 *points, s32 count);

static PPRet dc_thunk_gate_route_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s16 gate = (s16)a[0].v.i, path = (s16)a[1].v.i;

        dc_road_tables_load();
        r.i = (u32)(s32)gate_route_cross_find(&checkpoints[array_idx(gate, 10)], routes[array_idx(path, 4)].points, route_count(path));
    }
    return r;
}
const PPPortInfo dc_info_gate_route_cross_find = { "gate_route_cross_find", 0x800BA2B8u, "ii", 'i', 16, dc_thunk_gate_route_cross_find, 'g' };