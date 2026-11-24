/*
 * road_graph_link_build -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

void road_graph_link_build(RoadView *road, const RoadPointV *route);

static PPRet dc_thunk_road_graph_link_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        RoadPointV *route = nt_get_points(nt_word(0x801407F4u), map_net)   /* the word holds an unaligned N64 address: read as the word */;
        u32 base = nat_map_n64(road_graph.branches);
        s32 i;

        nt_road_gather(&road, 1, road_graph.branch_count);
        road_graph_link_build(&road, route);
        for (i = 0; i < road.count; i++) {
            const RoadBranchV *b = &road.branch[i];

            nt_put_u8(base + 16u * (u32)i + 1, (u8)b->next);
            nt_put_s16(base + 16u * (u32)i + 2, (s16)b->next_pos);
            nt_put_u8(base + 16u * (u32)i + 4, (u8)b->prev);
            nt_put_s16(base + 16u * (u32)i + 6, (s16)b->prev_pos);
            nt_put_u8(base + 16u * (u32)i + 8, (u8)b->section);
        }
        nt_road_free(&road);
        free(route);
    }
    return r;
}
const PPPortInfo dc_info_road_graph_link_build = { "road_graph_link_build", 0x800B9D68u, "", 'v', 32, dc_thunk_road_graph_link_build, 'g' };