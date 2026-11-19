/*
 * path_point_next — returns the next point index on a path.
 *
 * For point arg0 on path arg1: when arg0 + 1 equals the path's point count it
 * returns the loop checkpoint's first point for that path; otherwise arg0 + 1.
 *
 * ROM: 0x800B9338 (112 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s16 path_point_next(s16 point, s16 path);

s16 path_point_next(s16 point, s16 path)
{
    if (point + 1 == route_count(path))
        return cp_first_point(&checkpoints[nat_idx(cp_hdr.loop_checkpoint, 10)], path);
    return (s16)(point + 1);
}

PPRet pp_thunk_path_point_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)path_point_next((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_path_point_next = { "path_point_next", 0x800B9338u, "ii", 'i', 16, pp_thunk_path_point_next, 'g' };
