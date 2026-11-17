/*
 * AnimateTraffic — blit callback of the other-car markers.
 *
 * AnimID gives the viewing player (bits 8..11) and the tracked slot (bits 0..3). Hidden when the viewer is beyond the player count, in the debug state, with fewer
 * than two players, with the option 0x80156CE8 off, when the viewer's car is finished, when the slot has no car in the game, or when a non-viewer car is not
 * tracked (race_car_tracked). Otherwise it scales the marker from the blit width and places it for that viewer.
 *
 * ROM: 0x80108F40 (1320 bytes)
 */
#include "pp_rt.h"

static s32 pp_Hidden(u32 blt, s32 hide);
s32 pp_AnimateTraffic(u32 blt);

static
s32 pp_Hidden(u32 blt, s32 hide)
{
    {
        if (hide != pp_ld_s8(blt + 26 /*Blit.Hide*/))
            {
                pp_st_s8(blt + 26 /*Blit.Hide*/, (s8)hide);
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blt));
            }
        return pp_ld_s8(blt + 26 /*Blit.Hide*/);
    }
}

s32 pp_AnimateTraffic(u32 blt)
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
        view = (s32)((pp_ld_u32(blt + 44 /*Blit.AnimID*/) >> 8) & 15);
        width = pp_f2i_s32((f32)(s32)pp_ld_s16(blt + 20 /*Blit.Width*/) * 0.125f);
        height = pp_ld_s16(blt + 22 /*Blit.Height*/);
        if (view >= pp_ld_s16(0x80151AD0u) || (pp_ld_s32(0x801174B4u) & 8) || pp_ld_s16(0x801543CAu) < 2)
            {
                pp_st_u32(blt + 40 /*Blit.AnimFunc*/, 0);
                return pp_Hidden(blt, 1);
            }
        slot = (s16)(pp_ld_u32(blt + 44 /*Blit.AnimID*/) & 15);
        if (pp_Hidden(blt, !pp_ld_s8(0x80156CE8u) || pp_ld_s8(0x80152818u + (u32)view * 952u + 239 /*Car.mode*/) == 1))
            return 1;
        m = 0x8014A250u + (u32)slot * 2056u;
        if (!pp_ld_s16(m + 1992 /*Model.in_game*/))
            {
                pp_st_u32(blt + 40 /*Blit.AnimFunc*/, 0);
                return pp_Hidden(blt, 1);
            }
        if (pp_Hidden(blt, slot != view && !(s32)pp_call_i(0x800CF604u, "i", "race_car_tracked", 1, pp_ai((u32)slot))))
            return 1;
        gc = 0x80152818u + (u32)slot * 952u;
        view_car = 0x80152818u + (u32)view * 952u;
        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(gc + 8 /*Car.dr_pos*/ + 0 * 4u) - pp_ld_f32(view_car + 8 /*Car.dr_pos*/ + 0 * 4u));
        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(gc + 8 /*Car.dr_pos*/ + 1 * 4u) - pp_ld_f32(view_car + 8 /*Car.dr_pos*/ + 1 * 4u));
        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(gc + 8 /*Car.dr_pos*/ + 2 * 4u) - pp_ld_f32(view_car + 8 /*Car.dr_pos*/ + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 0), pp_ai(view_car + 44 /*Car.dr_uvs*/ + 0 * 12u));
        pp_st_s16(blt + 14 /*Blit.X*/, pp_f2i_s16((f32)pp_ld_s32(0x8011617Cu) * 0.5f));
        pp_st_s16(blt + 16 /*Blit.Y*/, 16);
        if (pp_ld_s8(0x80140A04u))
            {
                scale = 1.0f / 4.8e2f;
                ({ u32 _t1 = blt + 14 /*Blit.X*/; pp_st_s16(_t1, pp_cv_s16((f32)pp_ld_s16(_t1) + (-pp_ld_f32(_fp + 0 + 0 * 4u) * scale) * (f32)pp_ld_s32(0x8011617Cu))); });
            }
        else
            {
                scale = 1.0f / 4.8e2f;
                ({ u32 _t2 = blt + 14 /*Blit.X*/; pp_st_s16(_t2, pp_cv_s16((f32)pp_ld_s16(_t2) + (pp_ld_f32(_fp + 0 + 0 * 4u) * scale) * (f32)pp_ld_s32(0x8011617Cu))); });
            }
        ({ u32 _t3 = blt + 16 /*Blit.Y*/; pp_st_s16(_t3, pp_cv_s16((f32)pp_ld_s16(_t3) + (pp_ld_f32(_fp + 0 + 2 * 4u) * -scale) * (f32)pp_ld_s32(0x80116180u))); });
        if (pp_Hidden(blt, pp_ld_s16(blt + 14 /*Blit.X*/) < width || pp_ld_s16(blt + 14 /*Blit.X*/) > pp_ld_s32(0x8011617Cu) - width || pp_ld_s16(blt + 16 /*Blit.Y*/) < height || pp_ld_s16(blt + 16 /*Blit.Y*/) > pp_ld_s32(0x80116180u) - height))
            return 1;
        pp_st_s16(blt + 14 /*Blit.X*/, (s16)(pp_ld_s16(blt + 14 /*Blit.X*/) + pp_ld_s32(0x80116028u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 32u + (u32)view * 8u + 0 /*.x*/)));
        pp_st_s16(blt + 16 /*Blit.Y*/, (s16)(pp_ld_s16(blt + 16 /*Blit.Y*/) + pp_ld_s32(0x80116028u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 32u + (u32)view * 8u + 4 /*.y*/)));
        if (pp_ld_s8(m + 1996 /*Model.drone_type*/) == 2)
            pp_call_v(0x800FE5B0u, "iiii", "stat_race_update", 4, pp_ai(blt), pp_ai((u32)(s32)pp_ld_s16(m + 1990 /*Model.index*/)), pp_ai((u32)pp_f2i_s32((f32)(s32)pp_ld_s16(blt + 20 /*Blit.Width*/) * 0.125f)), pp_ai((u32)(s32)pp_ld_s16(blt + 22 /*Blit.Height*/)));
        else
            if (pp_ld_s8(m + 1996 /*Model.drone_type*/) == 1)
                pp_call_v(0x800FE5B0u, "iiii", "stat_race_update", 4, pp_ai(blt), pp_ai(5), pp_ai((u32)pp_f2i_s32((f32)(s32)pp_ld_s16(blt + 20 /*Blit.Width*/) * 0.125f)), pp_ai((u32)(s32)pp_ld_s16(blt + 22 /*Blit.Height*/)));
        ({ u32 _t6 = blt + 14 /*Blit.X*/; pp_st_s16(_t6, (s16)(pp_ld_s16(_t6) - pp_div_s32(width, 2))); });
        ({ u32 _t7 = blt + 16 /*Blit.Y*/; pp_st_s16(_t7, (s16)(pp_ld_s16(_t7) - pp_div_s32(height, 2))); });
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blt));
        return 1;
    }
}

PPRet pp_thunk_AnimateTraffic(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_AnimateTraffic(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_AnimateTraffic = { "AnimateTraffic", 0x80108F40u, "i", 'i', 32, pp_thunk_AnimateTraffic, 'g' };
