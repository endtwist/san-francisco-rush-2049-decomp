/*
 * path_walk_prev -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/track_b6.h"
#include "dc_road.h"

s32 path_walk_prev(const RoadView *road, s32 node, s32 pos, s32 *out_node, s32 *out_pos, s32 *dist, s32 stop_at_typed, s32 depth);

static PPRet dc_thunk_path_walk_prev(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        s32 out_node = (s32)nt_word(a[2].v.i), out_pos = (s32)nt_word(a[3].v.i), dist = (s32)nt_word(a[4].v.i);

        dc_road_tables_load();
        road = road_view();
        r.i = (u32)path_walk_prev(&road, (s32)a[0].v.i, (s32)a[1].v.i, &out_node, &out_pos, &dist, (s32)a[5].v.i, (s32)a[6].v.i);
        nt_set_word(a[2].v.i, (u32)out_node);
        nt_set_word(a[3].v.i, (u32)out_pos);
        nt_set_word(a[4].v.i, (u32)dist);
    }
    return r;
}
const PPPortInfo dc_info_path_walk_prev = { "path_walk_prev", 0x800D2E94u, "iiiiiii", 'i', 32, dc_thunk_path_walk_prev, 'g' };