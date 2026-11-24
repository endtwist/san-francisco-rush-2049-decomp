/*
 * gate_route_cross_find -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s16 gate_route_cross_find(const Checkpoint *gate, const RoadPointV *points, s32 count);

static PPRet dc_thunk_gate_route_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s16 gate = (s16)a[0].v.i, path = (s16)a[1].v.i;
        s32 count = route_count(path);
        RoadPointV *pts = nt_get_points_stride(nt_points_addr(routes[nat_idx(path, 4)].points), count, 8);

        r.i = (u32)(s32)gate_route_cross_find(&checkpoints[nat_idx(gate, 10)], pts, count);
        free(pts);
    }
    return r;
}
const PPPortInfo dc_info_gate_route_cross_find = { "gate_route_cross_find", 0x800BA2B8u, "ii", 'i', 16, dc_thunk_gate_route_cross_find, 'g' };