/*
 * path_nearest_point — returns the index of the closest point of a path set.
 *
 * Set "set" is route entry `set` (a point count and the 8-byte points). The
 * result is the index of the point with the smallest squared distance to pos
 * (three s16 components). The original kept the best index in a stack slot of
 * the ROM's frame, so an empty set returned that slot's old content; the native
 * function returns 0 there (no recorded call has an empty set).
 *
 * The point list is a typed parameter (the registry thunk gathers it from the loaded route).
 *
 * ROM: 0x800D2C10 (196 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s16 path_nearest_point(const RoadPointV *pos, const RoadPointV *points, s32 count);

s16 path_nearest_point(const RoadPointV *pos, const RoadPointV *points, s32 count)
{
    s16 best_index = 0;
    f32 min = 1.0e20f;
    s32 i;

    for (i = 0; i < count; i++) {
        f32 dx = (f32)(points[i].x - pos->x);
        f32 dy = (f32)(points[i].y - pos->y);
        f32 dz = (f32)(points[i].z - pos->z);
        f32 d = (dx * dx + dy * dy) + dz * dz;

        if (d < min) {
            min = d;
            best_index = (s16)i;
        }
    }
    return best_index;
}

PPRet pp_thunk_path_nearest_point(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s16 set = (s16)a[1].v.i;
        s32 count = route_count(set);
        RoadPointV pos;
        RoadPointV *pts = nt_get_points_stride(nt_points_addr(routes[nat_idx(set, 6)].points), count, 8);

        pos.x = nt_get_s16(a[0].v.i);
        pos.y = nt_get_s16(a[0].v.i + 2);
        pos.z = nt_get_s16(a[0].v.i + 4);
        r.i = (u32)(s32)path_nearest_point(&pos, pts, count);
        free(pts);
    }
    return r;
}
const PPPortInfo pp_info_path_nearest_point = { "path_nearest_point", 0x800D2C10u, "ii", 'i', 16, pp_thunk_path_nearest_point, 'g' };
