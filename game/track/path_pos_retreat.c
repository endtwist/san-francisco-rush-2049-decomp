/*
 * path_pos_retreat — moves a track position backward along the road nodes.
 *
 * Takes a node (segment), a distance within it, the amount to go back and two
 * output pointers. A negative segment is a plain lap distance: the amount is
 * subtracted, clamped at 0 or wrapped by the header total (map_net) when it
 * falls below the loop checkpoint's node. Otherwise, if the distance covers
 * the amount it is subtracted in the same node; if not, the function moves to
 * the node's previous node (descriptor +1) with the remainder (the recursion of
 * the original is a loop).
 *
 * The road descriptors are a typed parameter (the registry thunk gathers them from the loaded road).
 *
 * ROM: 0x800D2CDC (240 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

void path_pos_retreat(const RoadView *road, s32 segment, s32 distance, s32 amount, s32 *out_segment, s32 *out_distance);

void path_pos_retreat(const RoadView *road, s32 segment, s32 distance, s32 amount, s32 *out_segment, s32 *out_distance)
{
    const Checkpoint *loop = &checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)];

    while (segment >= 0 && distance < amount) {
        const RoadBranchV *b = road_branch(road, segment);

        amount -= distance;
        segment = b->next;
        distance = b->next_pos;
    }
    *out_segment = segment;
    *out_distance = distance - amount;
    if (segment < 0) {
        if (distance < loop->node) {
            if (*out_distance < 0)
                *out_distance = 0;
        } else {
            while (*out_distance < loop->node)
                *out_distance = *out_distance + map_net - loop->node;
        }
    }
}

PPRet pp_thunk_path_pos_retreat(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        s32 seg = (s32)nt_word(a[3].v.i), dist = (s32)nt_word(a[4].v.i);
        nt_road_gather(&road, 0, 256);
        path_pos_retreat(&road, (s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, &seg, &dist);
        nt_road_free(&road);
        nt_set_word(a[3].v.i, (u32)seg);
        nt_set_word(a[4].v.i, (u32)dist);
    }
    return r;
}
const PPPortInfo pp_info_path_pos_retreat = { "path_pos_retreat", 0x800D2CDCu, "iiiii", 'v', 32, pp_thunk_path_pos_retreat, 'g' };
