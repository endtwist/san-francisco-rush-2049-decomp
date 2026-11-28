/*
 * road_node_section_find -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the road descriptors as a typed RoadView (the loader's tables, made from the image by dc_road_tables_load) and the
 * section result as an s32 pointer: the word the original's third argument names is read before the call and written back after it.
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/track_b6.h"
#include "dc_road.h"

s32 road_node_section_find(const RoadView *road, s32 node, s32 pos, s32 *out, s32 depth);

static PPRet dc_thunk_road_node_section_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        s32 out = (s32)nt_word(a[2].v.i);

        dc_road_tables_load();
        road = road_view();
        r.i = (u32)road_node_section_find(&road, (s32)a[0].v.i, (s32)a[1].v.i, &out, (s32)a[3].v.i);
        nt_set_word(a[2].v.i, (u32)out);
    }
    return r;
}
const PPPortInfo dc_info_road_node_section_find = { "road_node_section_find", 0x800B9A0Cu, "iiii", 'i', 32, dc_thunk_road_node_section_find, 'g' };
