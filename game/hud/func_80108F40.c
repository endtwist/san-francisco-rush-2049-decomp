/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_80108F40
 *   ROM addr : 0x80108F40   size: 1320 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/dot_radar_traffic_20261005/candidate.c:func_80108F40 (attempt candidate, NOT byte-matched; whole file)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_80108F40.c. */
#include "pp_rt.h"

static s32 pp_Hidden(u32 blt, s32 hide);
s32 pp_func_80108F40(u32 blt);

static /* Hidden @ 0x00000000: mechanically ported by port.py */
s32 pp_Hidden(u32 blt, s32 hide)
{
    {
        if ((hide != ((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/))))))
            {
                pp_st_s8((blt + 26 /*Blit.Hide*/), ((s8)(hide)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
            }
        return ((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/))));
    }
}

/* func_80108F40 @ 0x80108F40: mechanically ported by port.py */
s32 pp_func_80108F40(u32 blt)
{
    PP_FRAME(_fp, 24);
    {
        s32 view;
        s16 slot;
        s32 width;
        s32 height;
        f32 scale;
        u32 gc;
        u32 view_car;
        u32 m;
        (view = (s32)(((s32)((((pp_ld_u32((blt + 44 /*Blit.AnimID*/)) >> 8)) & ((u32)(15)))))));
        (width = (s32)(pp_f2i_s32((((f32)(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))))) * 0x1.0000000000000p-3f))));
        (height = (s32)(((s32)(pp_ld_s16((blt + 22 /*Blit.Height*/))))));
        if ((((view >= ((s32)(pp_ld_s16(0x80151AD0u)))) || ((pp_ld_s32(0x801174B4u) & 8))) || (((s32)(pp_ld_s16(0x801543CAu))) < 2)))
            {
                pp_st_u32((blt + 40 /*Blit.AnimFunc*/), ((u32)(0)));
                return pp_Hidden(blt, 1);
            }
        (slot = (s16)(((s16)((pp_ld_u32((blt + 44 /*Blit.AnimID*/)) & ((u32)(15)))))));
        if (pp_Hidden(blt, ((!pp_ld_s8(0x80156CE8u)) || (((s32)(pp_ld_s8(((0x80152818u + (u32)(view) * 952u) + 239 /*Car.mode*/)))) == 1))))
            return 1;
        (m = (u32)((0x8014A250u + (u32)(slot) * 2056u)));
        if ((!pp_ld_s16((m + 1992 /*Model.in_game*/))))
            {
                pp_st_u32((blt + 40 /*Blit.AnimFunc*/), ((u32)(0)));
                return pp_Hidden(blt, 1);
            }
        if (pp_Hidden(blt, ((((s32)(slot)) != view) && (!((s32)pp_call_i(0x800CF604u, "i", "func_800CF604", 1, pp_ai((u32)(slot))))))))
            return 1;
        (gc = (u32)((0x80152818u + (u32)(slot) * 952u)));
        (view_car = (u32)((0x80152818u + (u32)(view) * 952u)));
        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32(((gc + 8 /*Car.dr_pos*/) + (u32)(0) * 4u)) - pp_ld_f32(((view_car + 8 /*Car.dr_pos*/) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32(((gc + 8 /*Car.dr_pos*/) + (u32)(1) * 4u)) - pp_ld_f32(((view_car + 8 /*Car.dr_pos*/) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32(((gc + 8 /*Car.dr_pos*/) + (u32)(2) * 4u)) - pp_ld_f32(((view_car + 8 /*Car.dr_pos*/) + (u32)(2) * 4u))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(((view_car + 44 /*Car.dr_uvs*/) + (u32)(0) * 12u))));
        pp_st_s16((blt + 14 /*Blit.X*/), pp_f2i_s16((((f32)(pp_ld_s32(0x8011617Cu))) * 0x1.0000000000000p-1f)));
        pp_st_s16((blt + 16 /*Blit.Y*/), ((s16)(16)));
        if (pp_ld_s8(0x80140A04u))
            {
                (scale = (f32)((0x1.0000000000000p+0f / 0x1.e000000000000p+8f)));
                ({ u32 _t1 = (blt + 14 /*Blit.X*/); pp_st_s16(_t1, pp_cv_s16((f32)pp_ld_s16(_t1) + (f32)((((-pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) * scale) * ((f32)(pp_ld_s32(0x8011617Cu))))))); });
            }
        else
            {
                (scale = (f32)((0x1.0000000000000p+0f / 0x1.e000000000000p+8f)));
                ({ u32 _t2 = (blt + 14 /*Blit.X*/); pp_st_s16(_t2, pp_cv_s16((f32)pp_ld_s16(_t2) + (f32)(((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * scale) * ((f32)(pp_ld_s32(0x8011617Cu))))))); });
            }
        ({ u32 _t3 = (blt + 16 /*Blit.Y*/); pp_st_s16(_t3, pp_cv_s16((f32)pp_ld_s16(_t3) + (f32)(((pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) * (-scale)) * ((f32)(pp_ld_s32(0x80116180u))))))); });
        if (pp_Hidden(blt, ((((((s32)(pp_ld_s16((blt + 14 /*Blit.X*/)))) < width) || (((s32)(pp_ld_s16((blt + 14 /*Blit.X*/)))) > (pp_ld_s32(0x8011617Cu) - width))) || (((s32)(pp_ld_s16((blt + 16 /*Blit.Y*/)))) < height)) || (((s32)(pp_ld_s16((blt + 16 /*Blit.Y*/)))) > (pp_ld_s32(0x80116180u) - height)))))
            return 1;
        ({ u32 _t4 = (blt + 14 /*Blit.X*/); pp_st_s16(_t4, (s16)((s32)pp_ld_s16(_t4) + (s32)(pp_ld_s32((((0x80116028u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(view) * 8u) + 0 /*.x*/))))); });
        ({ u32 _t5 = (blt + 16 /*Blit.Y*/); pp_st_s16(_t5, (s16)((s32)pp_ld_s16(_t5) + (s32)(pp_ld_s32((((0x80116028u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(view) * 8u) + 4 /*.y*/))))); });
        if ((((s32)(pp_ld_s8((m + 1996 /*Model.drone_type*/)))) == 2))
            pp_call_v(0x800FE5B0u, "iiii", "stat_race_update", 4, pp_ai((u32)(blt)), pp_ai((u32)(((s32)(pp_ld_s16((m + 1990 /*Model.index*/)))))), pp_ai((u32)(pp_f2i_s32((((f32)(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))))) * 0x1.0000000000000p-3f)))), pp_ai((u32)(((s32)(pp_ld_s16((blt + 22 /*Blit.Height*/)))))));
        else
            if ((((s32)(pp_ld_s8((m + 1996 /*Model.drone_type*/)))) == 1))
                pp_call_v(0x800FE5B0u, "iiii", "stat_race_update", 4, pp_ai((u32)(blt)), pp_ai((u32)(5)), pp_ai((u32)(pp_f2i_s32((((f32)(((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))))) * 0x1.0000000000000p-3f)))), pp_ai((u32)(((s32)(pp_ld_s16((blt + 22 /*Blit.Height*/)))))));
        ({ u32 _t6 = (blt + 14 /*Blit.X*/); pp_st_s16(_t6, (s16)((s32)pp_ld_s16(_t6) - (s32)(pp_div_s32(width, 2)))); });
        ({ u32 _t7 = (blt + 16 /*Blit.Y*/); pp_st_s16(_t7, (s16)((s32)pp_ld_s16(_t7) - (s32)(pp_div_s32(height, 2)))); });
        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
        return 1;
    }
}

PPRet pp_thunk_func_80108F40(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80108F40((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80108F40 = { "func_80108F40", 0x80108F40u, "i", 'i', 32, pp_thunk_func_80108F40, 'g' };
