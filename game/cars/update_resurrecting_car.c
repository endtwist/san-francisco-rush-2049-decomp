/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : track_select_handler
 *   ROM addr : 0x800D000C   size: 884 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/track_select_handler.c (byte-matched; lock src/blob/track_select_handler.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/cars/update_resurrecting_car.c (see docs/058). */
#include "pp_rt.h"

void pp_update_resurrecting_car(u32 m);

/* track_select_handler @ 0x800D000C: mechanically ported by port.py */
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
                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(_fp + 24 + 0 * 12u + 0 * 4u), pp_ai(m + 748 /*.uvs*/ + 0 * 12u + 0 * 4u));
                        if (pp_ld_s8(0x801427A1u))
                            {
                                pp_call_v(0x800CF290u, "i", "menu_video_settings", 1, pp_ai(m));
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
