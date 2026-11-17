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

s32 pp_car_proximity_test(u32 player_index, u32 point, u32 radius_in, u32 radial_error);

/* car_proximity_test @ 0x8010C6C8 */
s32 pp_car_proximity_test(u32 player_index, u32 point, u32 radius_in, u32 radial_error)
{
    PP_FRAME(_fp, 24);
    {
        f32 distance_squared;
        f32 gap;
        u32 player;
        s16 index;
        f32 radius;
        index = pp_ld_s16(player_index);
        player = 0x80152818u + (u32)index * 952u;
        radius = pp_ld_f32(radius_in);
        if (!pp_ld_s8(0x8014AA3Au + (u32)index * 2056u + 0 /*ProximityEnabled.enabled*/))
            return 0;
        {
            pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(point + 0 * 4u));
            pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(point + 1 * 4u));
            pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(point + 2 * 4u));
        }
        ;
        {
            pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(player + 8 /*ProximityPlayer.position*/ + 0 * 4u) - pp_ld_f32(_fp + 12 + 0 * 4u));
            pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(player + 8 /*ProximityPlayer.position*/ + 1 * 4u) - pp_ld_f32(_fp + 12 + 1 * 4u));
            pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(player + 8 /*ProximityPlayer.position*/ + 2 * 4u) - pp_ld_f32(_fp + 12 + 2 * 4u));
        }
        ;
        distance_squared = (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 0 + 1 * 4u)) + pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(_fp + 0 + 2 * 4u);
        radius = radius + 3.5f;
        gap = distance_squared - radius * radius;
        if (radial_error)
            pp_st_f32(radial_error, gap);
        return gap <= 0.0f;
    }
}

PPRet pp_thunk_car_proximity_test(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_car_proximity_test(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_car_proximity_test = { "car_proximity_test", 0x8010C6C8u, "iiii", 'i', 32, pp_thunk_car_proximity_test, 'g' };
