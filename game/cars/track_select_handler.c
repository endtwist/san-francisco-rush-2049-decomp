/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : track_select_handler
 *   ROM addr : 0x800D000C   size: 884 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/track_select_handler.c (byte-matched; lock src/blob/track_select_handler.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/track_select_handler.c (see docs/058). */
#include "pp_rt.h"

void pp_track_select_handler(u32 m);

/* track_select_handler @ 0x800D000C: mechanically ported by port.py */
void pp_track_select_handler(u32 m)
{
    PP_FRAME(_fp, 80);
    {
        f32 f32_state;
        f32 temp;
        f32 scale;
        s16 i;
        s16 node = (s16)(pp_ld_s16((m + 1990 /*.net_node*/)));
        u32 gc;
        if ((((s32)(pp_ld_s16((m + 1732 /*.moving_state*/)))) == 0))
            {
                pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32(((m + 1748 /*.init_pos*/) + (u32)(0) * 4u)) - pp_ld_f32(((m + 1632 /*.res_pos*/) + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32(((m + 1748 /*.init_pos*/) + (u32)(1) * 4u)) - pp_ld_f32(((m + 1632 /*.res_pos*/) + (u32)(1) * 4u))));
                pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32(((m + 1748 /*.init_pos*/) + (u32)(2) * 4u)) - pp_ld_f32(((m + 1632 /*.res_pos*/) + (u32)(2) * 4u))));
                (temp = (f32)((pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((_fp + 12)))) / ((f32)(8)))));
                if ((temp > ((f32)(100))))
                    {
                        (temp = (f32)(((f32)(100))));
                    }
                pp_call_v(0x800CFDECu, "iiifffi", "func_800CFDEC", 7, pp_ai((u32)((m + 1748 /*.init_pos*/))), pp_ai((u32)((m + 1632 /*.res_pos*/))), pp_ai((u32)(((s16)(3)))), pp_af(0x0.0p+0f), pp_af(pp_ld_f32(0x80154390u)), pp_af((pp_ld_f32(0x80154390u) / ((f32)(2)))), pp_ai((u32)((0x80161450u + (u32)(node) * 12u))));
                ({ u32 _t1 = ((0x80161450u + (u32)(node) * 12u) + (u32)(1) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(temp))); });
                ({ u32 _t2 = (m + 2004 /*.appearance*/); pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) & (s32)((~8)))); });
            }
        ({ u32 _t3 = (m + 1732 /*.moving_state*/); s16 _o = pp_ld_s16(_t3); s16 _n = (s16)(_o + 1); pp_st_s16(_t3, _n); _o; });
        (f32_state = (f32)((pp_ld_f32((m + 1812 /*.time*/)) - pp_ld_f32((m + 1736 /*.resurrect_time*/)))));
        if ((f32_state > pp_ld_f32(0x80154390u)))
            {
                if ((pp_ld_s32((m + 2004 /*.appearance*/)) & 16))
                    {
                        ({ u32 _t4 = (m + 2004 /*.appearance*/); pp_st_s32(_t4, (s32)((s32)pp_ld_s32(_t4) & (s32)((~16)))); });
                    }
                pp_st_s16((m + 1732 /*.moving_state*/), ((s16)((-2))));
                if (((((s32)(pp_ld_u8(((0x80153E88u + (u32)(node) * 8u) + 7 /*.state*/)))) == 6) || ((s32)(pp_ld_s16((m + 1994 /*.we_control*/))))))
                    {
                        pp_st_s8((m + 2015 /*.hide_car*/), ((s8)(0)));
                    }
            }
        else
            {
                if ((pp_ld_s32((m + 2004 /*.appearance*/)) & 16))
                    {
                        ({ u32 _t5 = (m + 2004 /*.appearance*/); pp_st_s32(_t5, (s32)((s32)pp_ld_s32(_t5) & (s32)((~16)))); });
                    }
                if ((f32_state < (pp_ld_f32(0x80154390u) / ((f32)(2)))))
                    {
                        (scale = (f32)((((((f32)(2)) * f32_state) * f32_state) / pp_ld_f32(0x80154390u))));
                        pp_call_v(0x800CFDECu, "iiifffi", "func_800CFDEC", 7, pp_ai((u32)((m + 1748 /*.init_pos*/))), pp_ai((u32)((0x80161450u + (u32)(node) * 12u))), pp_ai((u32)(((s16)(3)))), pp_af(((f32)(0x0.0p+0))), pp_af((pp_ld_f32(0x80154390u) / ((f32)(2)))), pp_af(scale), pp_ai((u32)((_fp + 0))));
                        pp_call_v(0x800CFDECu, "iiifffi", "func_800CFDEC", 7, pp_ai((u32)((m + 1692 /*.quat_start*/))), pp_ai((u32)((m + 1708 /*.quat_end*/))), pp_ai((u32)(((s16)(4)))), pp_af(((f32)(0x0.0p+0))), pp_af((pp_ld_f32(0x80154390u) / ((f32)(2)))), pp_af(scale), pp_ai((u32)((_fp + 60))));
                        pp_call_v(0x800CFE74u, "ii", "menu_vibration_test", 2, pp_ai((u32)((_fp + 60))), pp_ai((u32)((_fp + 24))));
                        (scale = (f32)((((f32)(1)) - ((((f32)(2)) * scale) / pp_ld_f32(0x80154390u)))));
                        if ((((s32)(pp_ld_u8(((0x80153E88u + (u32)(node) * 8u) + 7 /*.state*/)))) == 6))
                            {
                                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 3); (i++))
                                    {
                                        if ((fabsf(({ u32 _t6 = ((m + 544 /*.RWV*/) + (u32)(i) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) * (f32)(scale))); })) < 0x1.47ae140000000p-7f))
                                            {
                                                pp_st_f32(((m + 544 /*.RWV*/) + (u32)(i) * 4u), ((f32)(0)));
                                            }
                                    }
                            }
                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)((((_fp + 24) + (u32)(0) * 12u) + (u32)(0) * 4u))), pp_ai((u32)((((m + 748 /*.uvs*/) + (u32)(0) * 12u) + (u32)(0) * 4u))));
                        if (pp_ld_s8(0x801427A1u))
                            {
                                pp_call_v(0x800CF290u, "i", "menu_video_settings", 1, pp_ai((u32)(m)));
                            }
                    }
                else
                    {
                        pp_call_v(0x800CFDECu, "iiifffi", "func_800CFDEC", 7, pp_ai((u32)((0x80161450u + (u32)(node) * 12u))), pp_ai((u32)((m + 1632 /*.res_pos*/))), pp_ai((u32)(((s16)(3)))), pp_af((pp_ld_f32(0x80154390u) / ((f32)(2)))), pp_af(pp_ld_f32(0x80154390u)), pp_af(f32_state), pp_ai((u32)((_fp + 0))));
                    }
                pp_st_f32(((m + 556 /*.RWR*/) + (u32)(0) * 4u), pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)));
                pp_st_f32(((m + 556 /*.RWR*/) + (u32)(1) * 4u), pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)));
                pp_st_f32(((m + 556 /*.RWR*/) + (u32)(2) * 4u), pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)));
            }
    }
}

PPRet pp_thunk_track_select_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_select_handler((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_track_select_handler = { "track_select_handler", 0x800D000Cu, "i", 'v', 32, pp_thunk_track_select_handler, 'g' };
