/*
 * path_nearest_point -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s16 path_nearest_point(const RoadPointV *pos, const RoadPointV *points, s32 count);

static PPRet dc_thunk_path_nearest_point(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s16 set = (s16)a[1].v.i;
        s32 count = route_count(set);
        RoadPointV pos;
        RoadPointV *pts = nt_get_points_stride(nt_points_addr(routes[nat_idx(set, 6)].points), count, 8);

        pos.x = nt_get_s16(a[0].v.i);
        pos.y = nt_get_s16(a[0].v.i + 2);
        pos.z = nt_get_s16(a[0].v.i + 4);
        r.i = (u32)(s32)path_nearest_point(&pos, pts, count);
        free(pts);
    }
    return r;
}
const PPPortInfo dc_info_path_nearest_point = { "path_nearest_point", 0x800D2C10u, "ii", 'i', 16, dc_thunk_path_nearest_point, 'g' };