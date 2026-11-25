/*
 * path_nearest_point — returns the index of the closest point of a path set.
 *
 * Set "set" is route entry `set` (a point count and the points). The result is the index of the point
 * with the smallest squared distance to pos (three s16 components). The original kept the best index in
 * a stack slot, so an empty set returned that slot's old content; this function returns 0 there. The
 * points are the route list routes[set].points, read in place.
 *
 * ROM: 0x800D2C10 (196 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b6.h"

s16 path_nearest_point(const RoadPoint *pos, s16 set);

s16 path_nearest_point(const RoadPoint *pos, s16 set)
{
    s16 best_index = 0;
    f32 min = 1.0e20f;
    s32 count = route_count(set);
    s32 i;

    for (i = 0; i < count; i++) {
        const NlRoutePt8 *p = route_list_point(set, i);
        f32 dx = (f32)(p->x - pos->x);
        f32 dy = (f32)(p->y - pos->y);
        f32 dz = (f32)(p->z - pos->z);
        f32 d = (dx * dx + dy * dy) + dz * dz;

        if (d < min) {
            min = d;
            best_index = (s16)i;
        }
    }
    return best_index;
}
