/*
 * car_route_marker_init — resets a car's route marker to a path point.
 *
 * In the car record of the player in the state (0x80152818 + 952 * the s16 at
 * +1990, then the block at +788) it stores the point index (s16 at +36 of the
 * block), the float at 0x801543CC (+32), -1 (s16 +38), 20.0 (+0) and 0.0 (+4).
 *
 * ROM: 0x800C4C9C (92 bytes)
 */
#include "pp_rt.h"

void pp_car_route_marker_init(u32 arg0, s16 arg1);

/* car_route_marker_init @ 0x800C4C9C */
void pp_car_route_marker_init(u32 arg0, s16 arg1)
{
    {
        u32 temp_v0;
        temp_v0 = 0x80152818u + (u32)pp_ld_s16(arg0 + 1990 * 1u) * 952u + 236 /*.pad0EC*/ + 552 * 1u;
        pp_st_s16(temp_v0 + 36 * 1u, arg1);
        pp_st_f32(temp_v0 + 32 * 1u, pp_ld_f32(0x801543CCu));
        pp_st_s16(temp_v0 + 38 * 1u, -1);
        pp_st_f32(temp_v0 + 0 * 1u, 2.0e1f);
        pp_st_f32(temp_v0 + 4 * 1u, 0.0f);
    }
}

PPRet pp_thunk_car_route_marker_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_route_marker_init(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_route_marker_init = { "car_route_marker_init", 0x800C4C9Cu, "ii", 'v', 32, pp_thunk_car_route_marker_init, 'g' };
