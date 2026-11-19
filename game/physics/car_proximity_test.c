/*
 * car_proximity_test — tests whether a car is within reach of a point.
 *
 * player_index points at an s16 car index, point at an xyz vector and radius_in
 * at a float radius. Returns 0 at once if the car's enabled byte (0x8014AA3A +
 * index * 2056) is clear. Otherwise it computes the squared distance from the
 * car position to the point minus (radius + 3.5)^2, stores that gap through
 * radial_error when the pointer is non-null, and returns 1 when the gap is
 * zero or negative. The name does not match: no steering is applied.
 *
 * ROM: 0x8010C6C8 (260 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"

s32 pp_car_proximity_test(const s16 *player_index, const f32 *point, const f32 *radius_in, f32 *radial_error);

/* car_proximity_test @ 0x8010C6C8 */
s32 pp_car_proximity_test(const s16 *player_index, const f32 *point, const f32 *radius_in, f32 *radial_error)
{
    s16 index = *player_index;
    f32 radius = *radius_in;
    const CarData *player;
    f32 delta[3];
    f32 distance_squared;
    f32 gap;

    if (!NAT_AT(cars, index).done_a)
        return 0;
    player = &NAT_AT(game_car, index);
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

PPRet pp_thunk_car_proximity_test(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s16 index = (s16)nt_rd16(a[0].v.i);
    f32 point[3] = { nt_rdf(a[1].v.i), nt_rdf(a[1].v.i + 4), nt_rdf(a[1].v.i + 8) };
    f32 radius = nt_rdf(a[2].v.i);
    f32 gap = 0.0f;
    r.i = (u32)pp_car_proximity_test(&index, point, &radius, a[3].v.i ? &gap : NULL);
    if (a[3].v.i)
        nt_wrf(a[3].v.i, gap);
    return r;
}
const PPPortInfo pp_info_car_proximity_test = { "car_proximity_test", 0x8010C6C8u, "iiii", 'i', 32, pp_thunk_car_proximity_test, 'g' };
