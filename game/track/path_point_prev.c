/*
 * path_point_prev — returns the previous point index on a path.
 *
 * For point arg0 on path arg1: returns it unchanged when it is 0 and the
 * loop checkpoint is positive; the path's point count minus 1 when it is 0 or
 * equals the loop checkpoint's first point for that path; otherwise arg0 - 1.
 *
 * ROM: 0x800DC080 (160 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s16 path_point_prev(s16 point, s16 path);

s16 path_point_prev(s16 point, s16 path)
{
    if (point == 0 && cp_hdr.loop_checkpoint > 0)
        return point;
    if (point == 0 || point == cp_first_point(&checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)], path))
        return (s16)(route_count(path) - 1);
    return (s16)(point - 1);
}

PPRet pp_thunk_path_point_prev(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)path_point_prev((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_path_point_prev = { "path_point_prev", 0x800DC080u, "ii", 'i', 16, pp_thunk_path_point_prev, 'g' };
