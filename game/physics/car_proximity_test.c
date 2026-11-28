/*
 * car_proximity_test -- tests whether a car is within reach of a point.
 *
 * player_index points at an s16 car index, point at an xyz vector and radius_in at a float radius. Returns 0 at once if the car's done_a flag
 * is clear. Otherwise it computes the squared distance from the car record's position to the point minus (radius + 3.5)^2, stores that gap through
 * radial_error when the pointer is non-null, and returns 1 when the gap is zero or negative.
 *
 * ROM: 0x8010C6C8
 */
#include "native/types.h"
#include "native/array_bounds.h"

s32 pp_car_proximity_test(const s16 *player_index, const f32 *point, const f32 *radius_in, f32 *radial_error);

s32 pp_car_proximity_test(const s16 *player_index, const f32 *point, const f32 *radius_in, f32 *radial_error)
{
    s16 index = *player_index;
    f32 radius = *radius_in;
    const CarData *player;
    f32 delta[3];
    f32 distance_squared;
    f32 gap;

    if (!ARRAY_AT(cars, index).done_a)
        return 0;
    player = &ARRAY_AT(game_car, index);
    delta[0] = player->pos[0] - point[0];
    delta[1] = player->pos[1] - point[1];
    delta[2] = player->pos[2] - point[2];
    distance_squared = (delta[0] * delta[0] + delta[1] * delta[1]) + delta[2] * delta[2];
    radius = radius + 3.5f;
    gap = distance_squared - radius * radius;
    if (radial_error)
        *radial_error = gap;
    return gap <= 0.0f;
}
