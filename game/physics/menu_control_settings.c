/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_control_settings
 *   ROM addr : 0x800CF374   size: 656 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/menu_control_settings.c (byte-matched; lock src/blob/menu_control_settings.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/menu_control_settings.c (see docs/058). */
#include "pp_rt.h"

void pp_menu_control_settings(u32 m);

/* menu_control_settings @ 0x800CF374: mechanically ported by port.py */
void pp_menu_control_settings(u32 m)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)((m + 1760 /*.inituvs*/))), pp_ai((u32)((m + 748 /*.uvs*/))));
        if (pp_ld_s8(0x801427A1u))
            {
                pp_call_v(0x800CF290u, "i", "menu_video_settings", 1, pp_ai((u32)(m)));
            }
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)((m + 1760 /*.inituvs*/))), pp_ai((u32)((m + 1952 /*.uvs2*/))));
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)((m + 1760 /*.inituvs*/))), pp_ai((u32)(((0x80152818u + (u32)(pp_ld_s16((m + 1990 /*.slot*/))) * 952u) + 44 /*.uvs*/))));
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((m + 1796 /*.initoffset*/))), pp_ai((u32)((_fp + 0))), pp_ai((u32)((m + 748 /*.uvs*/))));
        {
            pp_st_f32(((m + 556 /*.RWR*/) + (u32)(0) * 4u), (pp_ld_f32(((m + 1748 /*.initpos*/) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))));
            pp_st_f32(((m + 556 /*.RWR*/) + (u32)(1) * 4u), (pp_ld_f32(((m + 1748 /*.initpos*/) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))));
            pp_st_f32(((m + 556 /*.RWR*/) + (u32)(2) * 4u), (pp_ld_f32(((m + 1748 /*.initpos*/) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
        }
        ;
        {
            pp_st_f32(((m + 1940 /*.EPRWR*/) + (u32)(0) * 4u), pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(0) * 4u)));
            pp_st_f32(((m + 1940 /*.EPRWR*/) + (u32)(1) * 4u), pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(1) * 4u)));
            pp_st_f32(((m + 1940 /*.EPRWR*/) + (u32)(2) * 4u), pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(2) * 4u)));
        }
        ;
        {
            pp_st_f32(((m + 1868 /*.base_RWR*/) + (u32)(0) * 4u), pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(0) * 4u)));
            pp_st_f32(((m + 1868 /*.base_RWR*/) + (u32)(1) * 4u), pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(1) * 4u)));
            pp_st_f32(((m + 1868 /*.base_RWR*/) + (u32)(2) * 4u), pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(2) * 4u)));
        }
        ;
        {
            pp_st_f32((((0x80152818u + (u32)(pp_ld_s16((m + 1990 /*.slot*/))) * 952u) + 8 /*.RWR*/) + (u32)(0) * 4u), pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(0) * 4u)));
            pp_st_f32((((0x80152818u + (u32)(pp_ld_s16((m + 1990 /*.slot*/))) * 952u) + 8 /*.RWR*/) + (u32)(1) * 4u), pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(1) * 4u)));
            pp_st_f32((((0x80152818u + (u32)(pp_ld_s16((m + 1990 /*.slot*/))) * 952u) + 8 /*.RWR*/) + (u32)(2) * 4u), pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(2) * 4u)));
        }
        ;
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(((pp_ld_u32((m + 0 /*.car*/)) + 112 /*.TIRER*/) + (u32)(i) * 12u))), pp_ai((u32)(((m + 580 /*.TIRERWR*/) + (u32)(i) * 12u))), pp_ai((u32)((m + 748 /*.uvs*/))));
                {
                    pp_st_f32((((m + 580 /*.TIRERWR*/) + (u32)(i) * 12u) + (u32)(0) * 4u), (pp_ld_f32((((m + 580 /*.TIRERWR*/) + (u32)(i) * 12u) + (u32)(0) * 4u)) + pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(0) * 4u))));
                    pp_st_f32((((m + 580 /*.TIRERWR*/) + (u32)(i) * 12u) + (u32)(1) * 4u), (pp_ld_f32((((m + 580 /*.TIRERWR*/) + (u32)(i) * 12u) + (u32)(1) * 4u)) + pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(1) * 4u))));
                    pp_st_f32((((m + 580 /*.TIRERWR*/) + (u32)(i) * 12u) + (u32)(2) * 4u), (pp_ld_f32((((m + 580 /*.TIRERWR*/) + (u32)(i) * 12u) + (u32)(2) * 4u)) + pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(2) * 4u))));
                }
                ;
                pp_st_f32(((m + 1484 /*.suscomp*/) + (u32)(i) * 4u), ((f32)(0)));
                pp_st_f32(((m + 1500 /*.tpcomp*/) + (u32)(i) * 4u), ((f32)(0)));
                pp_st_u16(((m + 1564 /*.roadcode*/) + (u32)(i) * 2u), ((u16)(8)));
                pp_st_u32(((m + 1548 /*.sviscode*/) + (u32)(i) * 4u), ((u32)(pp_ld_u16(((m + 1564 /*.roadcode*/) + (u32)(i) * 2u)))));
                pp_st_u16(((m + 1572 /*.roadboost*/) + (u32)(i) * 2u), ((u16)(0)));
                pp_st_u16(((m + 1580 /*.sound_flags*/) + (u32)(i) * 2u), ((u16)(0)));
                pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(((m + 244 /*.BODYR*/) + (u32)(i) * 12u))), pp_ai((u32)(((m + 628 /*.BODYRWR*/) + (u32)(i) * 12u))), pp_ai((u32)((m + 748 /*.uvs*/))));
                {
                    pp_st_f32((((m + 628 /*.BODYRWR*/) + (u32)(i) * 12u) + (u32)(0) * 4u), (pp_ld_f32((((m + 628 /*.BODYRWR*/) + (u32)(i) * 12u) + (u32)(0) * 4u)) + pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(0) * 4u))));
                    pp_st_f32((((m + 628 /*.BODYRWR*/) + (u32)(i) * 12u) + (u32)(1) * 4u), (pp_ld_f32((((m + 628 /*.BODYRWR*/) + (u32)(i) * 12u) + (u32)(1) * 4u)) + pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(1) * 4u))));
                    pp_st_f32((((m + 628 /*.BODYRWR*/) + (u32)(i) * 12u) + (u32)(2) * 4u), (pp_ld_f32((((m + 628 /*.BODYRWR*/) + (u32)(i) * 12u) + (u32)(2) * 4u)) + pp_ld_f32(((m + 556 /*.RWR*/) + (u32)(2) * 4u))));
                }
                ;
                {
                    pp_st_f32((((m + 676 /*.lastBODYRWR*/) + (u32)(i) * 12u) + (u32)(0) * 4u), pp_ld_f32((((m + 628 /*.BODYRWR*/) + (u32)(i) * 12u) + (u32)(0) * 4u)));
                    pp_st_f32((((m + 676 /*.lastBODYRWR*/) + (u32)(i) * 12u) + (u32)(1) * 4u), pp_ld_f32((((m + 628 /*.BODYRWR*/) + (u32)(i) * 12u) + (u32)(1) * 4u)));
                    pp_st_f32((((m + 676 /*.lastBODYRWR*/) + (u32)(i) * 12u) + (u32)(2) * 4u), pp_ld_f32((((m + 628 /*.BODYRWR*/) + (u32)(i) * 12u) + (u32)(2) * 4u)));
                }
                ;
            }
    }
}

PPRet pp_thunk_menu_control_settings(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_control_settings((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_control_settings = { "menu_control_settings", 0x800CF374u, "i", 'v', 32, pp_thunk_menu_control_settings, 'g' };
