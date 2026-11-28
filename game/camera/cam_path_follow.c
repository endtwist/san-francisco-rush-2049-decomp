/*
 * cam_path_follow — camera mode that follows a route point ahead of the car.
 *
 * With update == 0 it initialises the slot's route position (path_follow_point, path_follow_start_point, path_follow_route, and the timers
 * path_follow_start_clock and path_follow_covered). Otherwise it advances along the route's points (path_point_next) by a distance that depends on
 * elapsed time and car speed, raises the target 10 units, subtracts the camera position and calls cam_view_follow with the resulting vector.
 * rear_view_blend[slot] is zeroed.
 *
 * ROM: 0x800E8F10 (804 bytes)
 *
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "native/track_b6.h"

void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);
s16 path_point_next(s16 point, s16 path);

/* The camera of a view follows a point that runs along the car's route. Per view slot the state is the route point
 * the follow point is past (path_follow_point), the route (path_follow_route), the race clock it started at (path_follow_start_clock) and the distance it has
 * covered since the last point (path_follow_covered). The route's points are the route list routes[track].points, read in place. */
void cam_path_follow(s16 update, const CarData *object, const f32 *position, const f32 *matrix)
{
    s8 slot = object->view_slot;

    if (!update) {
        s16 start = (s16)pp_f2i_s32(position[0]);

        ARRAY_AT(path_follow_point, slot) = start;
        ARRAY_AT(path_follow_start_point, slot) = start;
        ARRAY_AT(path_follow_route, slot) = (s16)((u32)object->route >> 16);          /* the route: the high half of the car's route word */
        ARRAY_AT(path_follow_start_clock, slot) = race_clock;
        ARRAY_AT(path_follow_covered, slot) = 0.0f;
    } else {
        s16 track;
        s16 previous;
        s32 next;
        f32 amount;
        f32 length;
        f32 step[3];
        f32 target[3];
        const NlRoutePt8 *from;
        const NlRoutePt8 *to;

        if (ARRAY_AT(path_follow_start_clock, slot) > race_clock)
            ARRAY_AT(path_follow_start_clock, slot) = 0.0f;
        track = ARRAY_AT(path_follow_route, slot);
        amount = (race_clock - ARRAY_AT(path_follow_start_clock, slot)) * (100.0f + (f32)((s16)((u32)object->mph_branch >> 16) >> 2) * 1.4666667f) - ARRAY_AT(path_follow_covered, slot);
        for (previous = ARRAY_AT(path_follow_point, slot); ; ) {
            next = (s16)path_point_next(previous, track);
            from = route_list_point(track, previous);
            to = route_list_point(track, next);
            step[0] = (f32)(to->x - from->x);
            step[1] = (f32)(to->y - from->y);
            step[2] = (f32)(to->z - from->z);
            length = sqrtf((step[0] * step[0] + step[1] * step[1]) + step[2] * step[2]);
            if (length <= amount) {
                ARRAY_AT(path_follow_covered, slot) = ARRAY_AT(path_follow_covered, slot) + length;
                previous = (s16)next;
                ARRAY_AT(path_follow_point, slot) = (s16)next;
                amount = amount - length;
            } else {
                target[0] = (amount / length) * step[0] + (f32)(s32)from->x;
                target[1] = (amount / length) * step[1] + (f32)(s32)from->y;
                target[2] = (amount / length) * step[2] + (f32)(s32)from->z;
                break;
            }
        }
        target[1] = target[1] + 10.0f;
        target[0] = target[0] - position[0];
        target[1] = target[1] - position[1];
        target[2] = target[2] - position[2];
        ARRAY_AT(rear_view_blend, slot).blend = 0.0f;
        cam_view_follow(object, position, matrix, target);
    }
}
