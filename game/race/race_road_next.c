/*
 * race_road_next — the next road node along the main road or along a branch.
 *
 * branch < 0 is the main road: after the last node (idx + 1 equal to the road's node count, map_net) the next node is the one
 * the loop checkpoint sits on (cp_hdr.loop_checkpoint, Checkpoint.node), otherwise idx + 1; out_branch is -1. On branch b
 * the next node is idx + 1 until that is the branch's point count (num); there the road continues at the branch's end link
 * (prev_pos, and branch prev). out_idx is always written; out_branch may be NULL on the main road. The branch index names a
 * descriptor of road_graph.branches (a heap record, 16 bytes each).
 *
 * ROM: 0x800B9F60 (172 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_args.h"
#include "rom_calls.h"
#undef race_road_next   /* rom_calls.h: the registry call macro of this function */

void race_road_next(s32 branch, s32 idx, s32 *out_branch, s32 *out_idx);

void race_road_next(s32 branch, s32 idx, s32 *out_branch, s32 *out_idx)
{
    if (branch < 0) {
        if (idx + 1 == (s32)map_net) {
            s32 loop = cp_hdr.loop_checkpoint;
            NAT_IDX(loop, 10);
            *out_idx = checkpoints[loop].node;
        } else {
            *out_idx = idx + 1;
        }
        if (out_branch)
            *out_branch = -1;
    } else {
        const RoadBranch *br;
        NAT_IDX(branch, 256);
        br = (const RoadBranch *)nat_obj_at(NAT_SID_RoadBranch, nat_map_n64(road_graph.branches) + (u32)branch * 16u);
        if (idx + 1 == (s32)br->num) {
            *out_idx = br->prev_pos;
            *out_branch = br->prev;
        } else {
            *out_idx = idx + 1;
            *out_branch = branch;
        }
    }
}

PPRet pp_thunk_race_road_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 ob = 0, oi = 0;
    u32 pb = a[2].v.i, pi = a[3].v.i;
    race_road_next((s32)a[0].v.i, (s32)a[1].v.i, pb ? &ob : NULL, &oi);
    nat_st_u32(pi, (u32)oi);
    if (pb)
        nat_st_u32(pb, (u32)ob);
    return r;
}
const PPPortInfo pp_info_race_road_next = { "race_road_next", 0x800B9F60u, "iiii", 'v', 32, pp_thunk_race_road_next, 'h' };
