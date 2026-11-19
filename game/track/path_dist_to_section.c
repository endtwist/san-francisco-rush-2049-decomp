/*
 * path_dist_to_section — distance from a path point to the next section boundary.
 *
 * Takes a mode, a path, a point and a section (a checkpoint). Mode 0 measures
 * along the path's own point list, to the section's first point for that path
 * (adding the path's total when the point is past it). A negative path
 * measures along the lap, to the section's node (adding map_net when the
 * point is past it). Otherwise it measures to the section's second point for
 * that path when it is set, or adds the road descriptor's length and recurses
 * into the descriptor's parent.
 *
 * The road descriptors are a typed parameter (the registry thunk gathers them from the loaded road).
 *
 * ROM: 0x800D2A74 (412 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s32 path_dist_to_section(const RoadView *road, s32 mode, s32 path, s32 point, s32 sec);

s32 path_dist_to_section(const RoadView *road, s32 mode, s32 path, s32 point, s32 sec)
{
    const Checkpoint *cp = &checkpoints[nat_idx(sec, 10)];
    const Checkpoint *loop = &checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)];

    if (mode == 0) {
        if (cp_first_point(cp, path) < point)
            return route_count(path) - point + cp_first_point(cp, path) - (sec >= cp_hdr.loop_checkpoint ? (s32)cp_first_point(loop, path) : 0);
        return cp_first_point(cp, path) - point;
    }
    if (path < 0) {
        if (cp->node < point)
            return map_net - point + cp->node - (sec >= cp_hdr.loop_checkpoint ? (s32)loop->node : 0);
        return cp->node - point;
    }
    if (cp_second_point(cp, path) >= 0 && cp_second_point(cp, path) >= point)
        return cp_second_point(cp, path) - point;
    {
        const RoadBranchV *b = road_branch(road, path);
        return b->num_points + path_dist_to_section(road, mode, b->prev, b->prev_pos, sec) - point;
    }
}

PPRet pp_thunk_path_dist_to_section(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        RoadView road;
        nt_road_gather(&road, 0, 256);
        r.i = (u32)path_dist_to_section(&road, (s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
        nt_road_free(&road);
    }
    return r;
}
const PPPortInfo pp_info_path_dist_to_section = { "path_dist_to_section", 0x800D2A74u, "iiii", 'i', 32, pp_thunk_path_dist_to_section, 'g' };
