/*
 * update_resurrecting_car — per-frame respawn flight of a car.
 *
 * Runs while the car's moving_state (+1732) is 0 or more. On the first frame
 * (state 0) it takes the distance between the init position and the respawn
 * position, uses a lift of distance / 8 (at most 100) and builds a waypoint
 * for the car's node in the table at 0x80161450 (12 bytes per node): the
 * interpolated position raised by the lift. Every frame the state is
 * incremented and the time since resurrect_time is compared with the flight
 * duration (float at 0x80154390). In the first half the position eases from
 * init_pos to the waypoint and the orientation quaternion is interpolated
 * from quat_start to quat_end and rebuilt into the car matrix; in the second
 * half the position runs from the waypoint to res_pos. The position goes to
 * the car's reckoned position (+556). When the duration has passed the
 * state becomes -2 (picked up by check_if_finished_resurrecting) and the car
 * is unhidden if its slot kind is 6 or it is locally controlled. For slot
 * kind 6 the angular velocity is damped towards zero during the first half.
 *
 * ROM: 0x800D000C (884 bytes)
 */
#include "pp_rt.h"

void pp_update_resurrecting_car(u32 m);

void pp_update_resurrecting_car(u32 m)
{
    PP_FRAME(_fp, 80);
    {
        f32 f32_state;
        f32 temp;
        f32 scale;
        s16 i;
        s16 node = pp_ld_s16(m + 1990 /*.net_node*/);
        u32 gc;
        if (pp_ld_s16(m + 1732 /*.moving_state*/) == 0)
            {
                pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(m + 1748 /*.init_pos*/ + 0 * 4u) - pp_ld_f32(m + 1632 /*.res_pos*/ + 0 * 4u));
                pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(m + 1748 /*.init_pos*/ + 1 * 4u) - pp_ld_f32(m + 1632 /*.res_pos*/ + 1 * 4u));
                pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(m + 1748 /*.init_pos*/ + 2 * 4u) - pp_ld_f32(m + 1632 /*.res_pos*/ + 2 * 4u));
                temp = pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(_fp + 12)) / (f32)8;
                if (temp > (f32)100)
                    {
                        temp = (f32)100;
                    }
                pp_call_v(0x800CFDECu, "iiifffi", "interpolate", 7, pp_ai(m + 1748 /*.init_pos*/), pp_ai(m + 1632 /*.res_pos*/), pp_ai(3), pp_af(0.0f), pp_af(pp_ld_f32(0x80154390u)), pp_af(pp_ld_f32(0x80154390u) / (f32)2), pp_ai(0x80161450u + (u32)node * 12u));
                pp_st_f32(0x80161450u + (u32)node * 12u + 1 * 4u, pp_ld_f32(0x80161450u + (u32)node * 12u + 1 * 4u) + temp);
                pp_st_s32(m + 2004 /*.appearance*/, pp_ld_s32(m + 2004 /*.appearance*/) & ~8);
            }
        pp_st_s16(m + 1732 /*.moving_state*/, (s16)(pp_ld_s16(m + 1732 /*.moving_state*/) + 1));
        f32_state = pp_ld_f32(m + 1812 /*.time*/) - pp_ld_f32(m + 1736 /*.resurrect_time*/);
        if (f32_state > pp_ld_f32(0x80154390u))
            {
                if (pp_ld_s32(m + 2004 /*.appearance*/) & 16)
                    {
                        pp_st_s32(m + 2004 /*.appearance*/, pp_ld_s32(m + 2004 /*.appearance*/) & ~16);
                    }
                pp_st_s16(m + 1732 /*.moving_state*/, -2);
                if (pp_ld_u8(0x80153E88u + (u32)node * 8u + 7 /*.state*/) == 6 || pp_ld_s16(m + 1994 /*.we_control*/))
                    {
                        pp_st_s8(m + 2015 /*.hide_car*/, 0);
                    }
            }
        else
            {
                if (pp_ld_s32(m + 2004 /*.appearance*/) & 16)
                    {
                        pp_st_s32(m + 2004 /*.appearance*/, pp_ld_s32(m + 2004 /*.appearance*/) & ~16);
                    }
                if (f32_state < pp_ld_f32(0x80154390u) / (f32)2)
                    {
                        scale = (((f32)2 * f32_state) * f32_state) / pp_ld_f32(0x80154390u);
                        pp_call_v(0x800CFDECu, "iiifffi", "interpolate", 7, pp_ai(m + 1748 /*.init_pos*/), pp_ai(0x80161450u + (u32)node * 12u), pp_ai(3), pp_af((f32)0.0), pp_af(pp_ld_f32(0x80154390u) / (f32)2), pp_af(scale), pp_ai(_fp + 0));
                        pp_call_v(0x800CFDECu, "iiifffi", "interpolate", 7, pp_ai(m + 1692 /*.quat_start*/), pp_ai(m + 1708 /*.quat_end*/), pp_ai(4), pp_af((f32)0.0), pp_af(pp_ld_f32(0x80154390u) / (f32)2), pp_af(scale), pp_ai(_fp + 60));
                        pp_call_v(0x800CFE74u, "ii", "make_uvs_from_quat", 2, pp_ai(_fp + 60), pp_ai(_fp + 24));
                        scale = (f32)1 - ((f32)2 * scale) / pp_ld_f32(0x80154390u);
                        if (pp_ld_u8(0x80153E88u + (u32)node * 8u + 7 /*.state*/) == 6)
                            {
                                for (i = 0; i < 3; i++)
                                    {
                                        if (fabsf(pp_st_f32(m + 544 /*.RWV*/ + (u32)i * 4u, pp_ld_f32(m + 544 /*.RWV*/ + (u32)i * 4u) * scale)) < 0.01f)
                                            {
                                                pp_st_f32(m + 544 /*.RWV*/ + (u32)i * 4u, (f32)0);
                                            }
                                    }
                            }
                        pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(_fp + 24 + 0 * 12u + 0 * 4u), pp_ai(m + 748 /*.uvs*/ + 0 * 12u + 0 * 4u));
                        if (pp_ld_s8(0x801427A1u))
                            {
                                pp_call_v(0x800CF290u, "i", "car_orientation_renormalize", 1, pp_ai(m));
                            }
                    }
                else
                    {
                        pp_call_v(0x800CFDECu, "iiifffi", "interpolate", 7, pp_ai(0x80161450u + (u32)node * 12u), pp_ai(m + 1632 /*.res_pos*/), pp_ai(3), pp_af(pp_ld_f32(0x80154390u) / (f32)2), pp_af(pp_ld_f32(0x80154390u)), pp_af(f32_state), pp_ai(_fp + 0));
                    }
                pp_st_f32(m + 556 /*.RWR*/ + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u));
                pp_st_f32(m + 556 /*.RWR*/ + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u));
                pp_st_f32(m + 556 /*.RWR*/ + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u));
            }
    }
}

PPRet pp_thunk_update_resurrecting_car(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_update_resurrecting_car(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_update_resurrecting_car = { "update_resurrecting_car", 0x800D000Cu, "i", 'v', 32, pp_thunk_update_resurrecting_car, 'g' };
