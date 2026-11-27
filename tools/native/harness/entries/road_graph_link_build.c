/*
 * road_graph_link_build -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_track_b6.h"
#include "dc_road.h"

void road_graph_link_build(RoadView *road, const RoadPoint *route);

static PPRet dc_thunk_road_graph_link_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        u32 base;
        s32 i;

        dc_road_tables_load();
        road = road_view();
        base = road.count > 0 ? nat_map_n64(road_graph.branches) : 0;
        road_graph_link_build(&road, route_pts->pts);
        dc_road_tables_unload(1);     /* the links go into the image's records, as the original wrote them */
        for (i = 0; i < road.count; i++) {
            const RoadBranch *b = &road.branch[i];

            nt_put_u8(base + 16u * (u32)i + 1, (u8)b->next);
            nt_put_s16(base + 16u * (u32)i + 2, (s16)b->next_pos);
            nt_put_u8(base + 16u * (u32)i + 4, (u8)b->prev);
            nt_put_s16(base + 16u * (u32)i + 6, (s16)b->prev_pos);
            nt_put_u8(base + 16u * (u32)i + 8, (u8)b->section);
        }
    }
    return r;
}
const PPPortInfo dc_info_road_graph_link_build = { "road_graph_link_build", 0x800B9D68u, "", 'v', 32, dc_thunk_road_graph_link_build, 'g' };