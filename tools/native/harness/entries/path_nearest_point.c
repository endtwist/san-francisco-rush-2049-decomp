/*
 * path_nearest_point -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/track_b6.h"
#include "dc_road.h"

s16 path_nearest_point(const RoadPoint *pos, s16 set);

static PPRet dc_thunk_path_nearest_point(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadPoint pos;

        dc_road_tables_load();
        pos.x = nt_get_s16(a[0].v.i);
        pos.y = nt_get_s16(a[0].v.i + 2);
        pos.z = nt_get_s16(a[0].v.i + 4);
        r.i = (u32)(s32)path_nearest_point(&pos, (s16)a[1].v.i);
    }
    return r;
}
const PPPortInfo dc_info_path_nearest_point = { "path_nearest_point", 0x800D2C10u, "ii", 'i', 16, dc_thunk_path_nearest_point, 'g' };