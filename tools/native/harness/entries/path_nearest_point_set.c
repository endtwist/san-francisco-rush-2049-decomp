/*
 * path_nearest_point_set -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"
#include "native/track_b6.h"
#include "dc_road.h"

void path_nearest_point_set(Car *state, s16 selector, s16 point);

static PPRet dc_thunk_path_nearest_point_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    dc_road_tables_load();
    path_nearest_point_set((Car *)n64_map_host(a[0].v.i), (s16)a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo dc_info_path_nearest_point_set = { "path_nearest_point_set", 0x800C4CF8u, "iii", 'v', 32, dc_thunk_path_nearest_point_set, 'g' };