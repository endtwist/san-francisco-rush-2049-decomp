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
#include "native/types.h"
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
