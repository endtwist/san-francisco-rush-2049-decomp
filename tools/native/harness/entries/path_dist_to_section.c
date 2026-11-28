/*
 * path_dist_to_section -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/track_b6.h"
#include "dc_road.h"

s32 path_dist_to_section(const RoadView *road, s32 mode, s32 path, s32 point, s32 sec);

static PPRet dc_thunk_path_dist_to_section(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;

        dc_road_tables_load();
        road = road_view();
        r.i = (u32)path_dist_to_section(&road, (s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    }
    return r;
}
const PPPortInfo dc_info_path_dist_to_section = { "path_dist_to_section", 0x800D2A74u, "iiii", 'i', 32, dc_thunk_path_dist_to_section, 'g' };