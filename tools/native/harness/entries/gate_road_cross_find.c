/*
 * gate_road_cross_find -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s16 gate_road_cross_find(const RoadPointV *points, s32 count, s16 gate_index);

static PPRet dc_thunk_gate_road_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s32 count = (s32)map_net;
        RoadPointV *pts = nt_get_points(route_pts ? nat_map_n64(route_pts) : 0, count);

        r.i = (u32)(s32)gate_road_cross_find(pts, count, (s16)a[0].v.i);
        free(pts);
    }
    return r;
}
const PPPortInfo dc_info_gate_road_cross_find = { "gate_road_cross_find", 0x800BA61Cu, "i", 'i', 16, dc_thunk_gate_road_cross_find, 'g' };