/*
 * path_pos_advance -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/track_b6.h"
#include "dc_road.h"

void path_pos_advance(const RoadView *road, s32 mode, s32 segment, s32 distance, s32 increment, s32 *out_segment, s32 *out_distance);

static PPRet dc_thunk_path_pos_advance(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        s32 seg = (s32)nt_word(a[4].v.i), dist = (s32)nt_word(a[5].v.i);

        dc_road_tables_load();
        road = road_view();
        path_pos_advance(&road, (s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, &seg, &dist);
        nt_set_word(a[4].v.i, (u32)seg);
        nt_set_word(a[5].v.i, (u32)dist);
    }
    return r;
}
const PPPortInfo dc_info_path_pos_advance = { "path_pos_advance", 0x800D2928u, "iiiiii", 'v', 32, dc_thunk_path_pos_advance, 'g' };