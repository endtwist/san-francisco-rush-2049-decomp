/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : render_large_objects
 *   ROM addr : 0x800F93A0   size: 5652 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/render_large_objects/group.c (byte-matched; lock src/blob/groups/render_large_objects/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/render_large_objects.c (see docs/058). */
#include "pp_rt.h"

static f32 pp_func_800F92C8(f32 in_bound1, f32 in_bound2, f32 input, f32 out_bound1, f32 out_bound2);
void pp_render_large_objects(void);

/* NOTE: render_large_objects.car_distance: ROM stack slot 188(sp) of the 472-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: render_large_objects.delta: ROM stack slot 340(sp) of the 472-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: render_large_objects.place: ROM stack slot 376(sp) of the 472-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: render_large_objects.cars_in_order: ROM stack slot 392(sp) of the 472-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: render_large_objects.car_in_conflict: ROM stack slot 404(sp) of the 472-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: render_large_objects.drones: ROM stack slot 416(sp) of the 472-byte frame (data/romslots.txt, verified in retail code) */

/* NOTE: render_large_objects.humans: ROM stack slot 428(sp) of the 472-byte frame (data/romslots.txt, verified in retail code) */

static /* func_800F92C8 @ 0x800F92C8: mechanically ported by port.py */
f32 pp_func_800F92C8(f32 in_bound1, f32 in_bound2, f32 input, f32 out_bound1, f32 out_bound2)
{
    {
        f32 slope;
        f32 offset;
        if ((in_bound1 < in_bound2))
            {
                if ((input < in_bound1))
                    return out_bound1;
                else
                    if ((input > in_bound2))
                        return out_bound2;
            }
        else
            {
                if ((input < in_bound2))
                    return out_bound2;
                else
                    if ((input > in_bound1))
                        return out_bound1;
            }
        if ((fabsf((in_bound1 - in_bound2)) < 0x1.0624de0000000p-10f))
            return ((((out_bound1 + out_bound2)) * 0x1.0000000000000p-1f));
        (slope = (f32)((((out_bound1 - out_bound2)) / ((in_bound1 - in_bound2)))));
        (offset = (f32)((out_bound1 - (slope * in_bound1))));
        return (((slope * input) + offset));
    }
}

/* render_large_objects @ 0x800F93A0: mechanically ported by port.py */
void pp_render_large_objects(void)
{
    PP_FRAME(_fp, 488);
    u32 _fp_rom = _fp + 16;   /* the ROM's 472-byte frame (data/romslots.txt) */
    {
        s16 i;
        s16 j;
        s16 k;
        s16 indx;
        s16 index;
        s16 index2;
        s16 index3;
        s16 temp;
        s16 high_index;
        s16 high_place;
        s16 my_place;
        s16 ttype;
        s16 num_humans;
        s16 num_drones;
        f32 scale;
        f32 delta_dist;
        f32 delta_dist2;
        f32 slope;
        f32 offset;
        f32 time_scale;
        f32 target_dist;
        f32 max_brake;
        f32 min_brake;
        f32 max_boost;
        f32 min_boost;
        f32 temp1;
        f32 place_scale;
        f32 diff_scale;
        u32 m;
        u32 gc;
        pp_call_v(0x800DE860u, "", "func_800DE860", 0);
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s8(0x80152744u)))); (i++))
            {
                (high_place = (s16)(pp_ld_s16(((0x8014A250u + (u32)(i) * 2056u) + 1990 /*.slot*/))));
                pp_st_s16(((_fp_rom + 376) + (u32)(high_place) * 2u), ((s16)(pp_ld_s8(((0x80152818u + (u32)(high_place) * 952u) + 238 /*.place*/)))));
            }
        (num_humans = (s16)((num_drones = (s16)(((s16)(0))))));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s8(0x80152744u)))); (i++))
            {
                (index = (s16)(((s16)(0))));
                for ((j = (s16)(((s16)(0)))); (((s32)(j)) < ((s32)(pp_ld_s8(0x80152744u)))); (j++))
                    {
                        (index = (s16)(pp_ld_s16(((0x8014A250u + (u32)(j) * 2056u) + 1990 /*.slot*/))));
                        if ((((s32)(pp_ld_s16(((_fp_rom + 376) + (u32)(index) * 2u)))) == ((s32)(i))))
                            break;
                    }
                pp_st_s16(((_fp_rom + 392) + (u32)(i) * 2u), index);
                if ((((s32)(pp_ld_s8(((0x8014A250u + (u32)(index) * 2056u) + 1996 /*.drone_type*/)))) == 2))
                    pp_st_s16(((_fp_rom + 428) + (u32)((num_humans++)) * 2u), index);
                else
                    pp_st_s16(((_fp_rom + 416) + (u32)((num_drones++)) * 2u), index);
            }
        for (((i = (s16)(((s16)(0)))), (j = (s16)(((s16)(0))))); (((s32)(i)) < ((s32)(num_drones))); (i++))
            pp_st_s16(((0x80152818u + (u32)(pp_ld_s16(((_fp_rom + 416) + (u32)(i) * 2u))) * 952u) + 854 /*.weight_index*/), i);
        if ((pp_ld_s32(0x801174B4u) & 8))
            {
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s8(0x80152744u)))); (i++))
                    {
                        (index = (s16)(pp_ld_s16(((0x8014A250u + (u32)(i) * 2056u) + 1990 /*.slot*/))));
                        if ((((s32)(pp_ld_s8(((0x8014A250u + (u32)(index) * 2056u) + 1996 /*.drone_type*/)))) == 1))
                            pp_st_f32(((0x8014A250u + (u32)(index) * 2056u) + 2028 /*.drone_scale*/), ((f32)(1)));
                    }
                return;
            }
        if (num_drones)
            {
                if ((pp_ld_f32(0x801543CCu) < ((f32)(5))))
                    {
                        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(num_drones))); (i++))
                            {
                                (j = (s16)(((s16)(((((s32)(num_drones)) - ((s32)(i))) - 1)))));
                                pp_st_f32(((0x8014A250u + (u32)(pp_ld_s16(((_fp_rom + 416) + (u32)(i) * 2u))) * 2056u) + 2032 /*.time_boost*/), (((((f32)(j)) * 0x1.47ae140000000p-6f)) + 0x1.f5c2900000000p-1f));
                                pp_st_f32(((0x8014A250u + (u32)(pp_ld_s16(((_fp_rom + 416) + (u32)(i) * 2u))) * 2056u) + 2028 /*.drone_scale*/), ((f32)(1)));
                            }
                    }
                else
                    {
                        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s8(0x80152744u)))); (i++))
                            {
                                (index = (s16)(pp_ld_s16(((0x8014A250u + (u32)(i) * 2056u) + 1990 /*.slot*/))));
                                pp_st_s16(((_fp_rom + 404) + (u32)(index) * 2u), ((s16)(0)));
                                (gc = (u32)((0x80152818u + (u32)(index) * 952u)));
                                for ((j = (s16)(i)); (((s32)(j)) < ((s32)(pp_ld_s8(0x80152744u)))); (j++))
                                    {
                                        (index2 = (s16)(pp_ld_s16(((0x8014A250u + (u32)(j) * 2056u) + 1990 /*.slot*/))));
                                        if ((((s32)(index)) == ((s32)(index2))))
                                            pp_st_f32((((_fp_rom + 188) + (u32)(index) * 24u) + (u32)(index2) * 4u), ((f32)(99999999)));
                                        else
                                            {
                                                for ((k = (s16)(((s16)(0)))); (((s32)(k)) < 3); (k++))
                                                    pp_st_f32(((_fp_rom + 340) + (u32)(k) * 4u), (pp_ld_f32(((gc + 8 /*.dr_pos*/) + (u32)(k) * 4u)) - pp_ld_f32((((0x80152818u + (u32)(index2) * 952u) + 8 /*.dr_pos*/) + (u32)(k) * 4u))));
                                                (delta_dist = (f32)((((pp_ld_f32(((_fp_rom + 340) + (u32)(0) * 4u)) * pp_ld_f32(((_fp_rom + 340) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp_rom + 340) + (u32)(1) * 4u)) * pp_ld_f32(((_fp_rom + 340) + (u32)(1) * 4u)))) + (pp_ld_f32(((_fp_rom + 340) + (u32)(2) * 4u)) * pp_ld_f32(((_fp_rom + 340) + (u32)(2) * 4u))))));
                                                pp_st_f32((((_fp_rom + 188) + (u32)(index) * 24u) + (u32)(index2) * 4u), pp_st_f32((((_fp_rom + 188) + (u32)(index2) * 24u) + (u32)(index) * 4u), delta_dist));
                                            }
                                    }
                            }
                        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(num_drones))); (i++))
                            pp_st_s16(((0x8014A250u + (u32)(pp_ld_s16(((_fp_rom + 416) + (u32)(i) * 2u))) * 2056u) + 2022 /*.drone_target*/), pp_ld_s16(((_fp_rom + 416) + (u32)(i) * 2u)));
                        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(num_humans))); (i++))
                            {
                                for ((j = (s16)(((s16)((((s32)(i)) + 1))))); (((s32)(j)) < ((s32)(num_humans))); (j++))
                                    {
                                        if ((pp_ld_f32((((_fp_rom + 188) + (u32)(pp_ld_s16(((_fp_rom + 428) + (u32)(i) * 2u))) * 24u) + (u32)(pp_ld_s16(((_fp_rom + 428) + (u32)(j) * 2u))) * 4u)) < ((f32)((70 * 70)))))
                                            {
                                                ({ u32 _t1 = ((_fp_rom + 404) + (u32)(pp_ld_s16(((_fp_rom + 428) + (u32)(i) * 2u))) * 2u); pp_st_s16(_t1, (s16)((s32)pp_ld_s16(_t1) + (s32)(10))); });
                                                ({ u32 _t2 = ((_fp_rom + 404) + (u32)(pp_ld_s16(((_fp_rom + 428) + (u32)(j) * 2u))) * 2u); pp_st_s16(_t2, (s16)((s32)pp_ld_s16(_t2) + (s32)(10))); });
                                            }
                                    }
                            }
                        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(num_humans))); (i++))
                            {
                                if ((((s32)(pp_ld_s16(((_fp_rom + 404) + (u32)(pp_ld_s16(((_fp_rom + 428) + (u32)(i) * 2u))) * 2u)))) < 10))
                                    {
                                        (index = (s16)(pp_ld_s16(((_fp_rom + 428) + (u32)(i) * 2u))));
                                        (my_place = (s16)(pp_ld_s16(((_fp_rom + 376) + (u32)(index) * 2u))));
                                        (index2 = (s16)((index3 = (s16)(((s16)((-1)))))));
                                        if ((((s32)(my_place)) > 0))
                                            {
                                                (j = (s16)(pp_ld_s16(((_fp_rom + 392) + (u32)((((s32)(my_place)) - 1)) * 2u))));
                                                if (((((s32)(pp_ld_s8(((0x8014A250u + (u32)(j) * 2056u) + 1996 /*.drone_type*/)))) == 1) && (((s32)(pp_ld_s16(((_fp_rom + 404) + (u32)(j) * 2u)))) == 0)))
                                                    (index2 = (s16)(j));
                                            }
                                        if ((((s32)(my_place)) < (((s32)(pp_ld_s8(0x80152744u))) - 1)))
                                            {
                                                (j = (s16)(pp_ld_s16(((_fp_rom + 392) + (u32)((((s32)(my_place)) + 1)) * 2u))));
                                                if (((((s32)(pp_ld_s8(((0x8014A250u + (u32)(j) * 2056u) + 1996 /*.drone_type*/)))) == 1) && (((s32)(pp_ld_s16(((_fp_rom + 404) + (u32)(j) * 2u)))) == 0)))
                                                    (index3 = (s16)(j));
                                            }
                                        if (((((s32)(index2)) != (-1)) && (((s32)(index3)) != (-1))))
                                            {
                                                if ((pp_ld_f32((((_fp_rom + 188) + (u32)(index3) * 24u) + (u32)(index) * 4u)) < pp_ld_f32((((_fp_rom + 188) + (u32)(index2) * 24u) + (u32)(index) * 4u))))
                                                    (index2 = (s16)(index3));
                                            }
                                        else
                                            if ((((s32)(index2)) == (-1)))
                                                (index2 = (s16)(index3));
                                        if ((((s32)(index2)) != (-1)))
                                            {
                                                ({ u32 _t3 = ((_fp_rom + 404) + (u32)(index) * 2u); s16 _o = pp_ld_s16(_t3); s16 _n = (s16)(_o + 1); pp_st_s16(_t3, _n); _o; });
                                                ({ u32 _t4 = ((_fp_rom + 404) + (u32)(index2) * 2u); s16 _o = pp_ld_s16(_t4); s16 _n = (s16)(_o + 1); pp_st_s16(_t4, _n); _o; });
                                                pp_st_s16(((0x8014A250u + (u32)(index2) * 2056u) + 2022 /*.drone_target*/), index);
                                            }
                                    }
                            }
                        for ((indx = (s16)(((s16)(0)))); (((s32)(indx)) < ((s32)(pp_ld_s8(0x80152744u)))); (indx++))
                            {
                                (index = (s16)(pp_ld_s16(((0x8014A250u + (u32)(indx) * 2056u) + 1990 /*.slot*/))));
                                if (pp_ld_s16(((0x8014A250u + (u32)(index) * 2056u) + 1994 /*.we_control*/)))
                                    {
                                        (index2 = (s16)(pp_ld_s16(((0x8014A250u + (u32)(index) * 2056u) + 2022 /*.drone_target*/))));
                                        (my_place = (s16)(pp_ld_s16(((_fp_rom + 376) + (u32)(index) * 2u))));
                                        if ((((s32)(pp_ld_s8(0x80152030u))) == 5))
                                            (place_scale = (f32)(((f32)(0))));
                                        else
                                            if ((((s32)(my_place)) == 0))
                                                (place_scale = (f32)((0x1.0000000000000p-1f / ((f32)(((((s32)(pp_ld_s8(0x80152744u))) - 1)))))));
                                            else
                                                (place_scale = (f32)((((f32)(my_place)) / ((f32)(((((s32)(pp_ld_s8(0x80152744u))) - 1)))))));
                                        (diff_scale = (f32)((0x1.0000000000000p+0f - (((f32)(pp_ld_s8(0x80152030u))) / 0x1.4000000000000p+2f))));
                                        if ((pp_ld_s32(0x8014A110u) == 3))
                                            {
                                                (temp = (s16)(((s16)(pp_ld_s8(0x8014978Cu)))));
                                                if (pp_ld_s8(0x80152570u))
                                                    (high_index = (s16)(((s16)(6))));
                                                else
                                                    (high_index = (s16)(((s16)(0))));
                                                (diff_scale = (f32)((f32)diff_scale * (f32)(((((f32)(pp_ld_s16(((0x80154484u + (u32)(pp_ld_s16(((0x8014A250u + (u32)(index) * 2056u) + 1990 /*.slot*/))) * 76u) + (u32)((((s32)(temp)) + ((s32)(high_index)))) * 2u)))) * 0x1.0000000000000p-3f) + 0x1.8000000000000p-1f))));
                                            }
                                        (max_boost = (f32)((((((0x1.0000000000000p+0f - 0x1.19999a0000000p+0f)) * diff_scale) + 0x1.19999a0000000p+0f) - (place_scale * (((((0x1.3333340000000p-3f - 0x1.99999a0000000p-5f)) * diff_scale) + 0x1.99999a0000000p-5f))))));
                                        (min_boost = (f32)((0x1.0000000000000p+0f - (place_scale * (((((0x1.eb851e0000000p-5f - 0x1.47ae140000000p-6f)) * diff_scale) + 0x1.47ae140000000p-6f))))));
                                        (max_brake = (f32)((0x1.cccccc0000000p-1f - (place_scale * (((((0x1.3333340000000p-1f - 0x1.99999a0000000p-4f)) * diff_scale) + 0x1.99999a0000000p-4f))))));
                                        (min_brake = (f32)((((((0x1.eb851e0000000p-1f - 0x1.0000000000000p+0f)) * diff_scale) + 0x1.0000000000000p+0f) - (place_scale * (((((0x1.99999a0000000p-5f - 0x1.47ae140000000p-6f)) * diff_scale) + 0x1.47ae140000000p-6f))))));
                                        if ((((s32)(index2)) != ((s32)(index))))
                                            {
                                                (delta_dist = (f32)((pp_ld_f32(((0x80152818u + (u32)(index) * 952u) + 256 /*.distance*/)) - pp_ld_f32(((0x80152818u + (u32)(index2) * 952u) + 256 /*.distance*/)))));
                                                if ((delta_dist < ((f32)((-20)))))
                                                    {
                                                        (time_scale = (f32)(pp_func_800F92C8(((f32)((-300))), ((f32)((-60))), delta_dist, max_boost, min_boost)));
                                                        (scale = (f32)(min_brake));
                                                    }
                                                else
                                                    {
                                                        if ((((s32)(pp_ld_s16(((_fp_rom + 404) + (u32)(index2) * 2u)))) <= 1))
                                                            {
                                                                (scale = (f32)(pp_func_800F92C8(((f32)(200)), ((f32)(60)), delta_dist, max_brake, min_brake)));
                                                                (time_scale = (f32)(min_boost));
                                                            }
                                                        else
                                                            {
                                                                (scale = (f32)(min_brake));
                                                                (time_scale = (f32)(min_boost));
                                                            }
                                                    }
                                            }
                                        else
                                            {
                                                if ((((s32)(my_place)) == 0))
                                                    {
                                                        (index2 = (s16)(pp_ld_s16(((_fp_rom + 392) + (u32)(1) * 2u))));
                                                        (delta_dist = (f32)((pp_ld_f32(((0x80152818u + (u32)(index) * 952u) + 256 /*.distance*/)) - pp_ld_f32(((0x80152818u + (u32)(index2) * 952u) + 256 /*.distance*/)))));
                                                        if ((delta_dist < ((f32)(200))))
                                                            {
                                                                (time_scale = (f32)(pp_func_800F92C8(((f32)(200)), ((f32)(0)), delta_dist, min_boost, max_boost)));
                                                                (scale = (f32)(min_brake));
                                                            }
                                                        else
                                                            {
                                                                (scale = (f32)(pp_func_800F92C8(((f32)(500)), ((f32)(200)), delta_dist, max_brake, min_brake)));
                                                                (time_scale = (f32)(min_boost));
                                                            }
                                                    }
                                                else
                                                    if ((((s32)(my_place)) == (((s32)(pp_ld_s8(0x80152744u))) - 1)))
                                                        {
                                                            (index2 = (s16)(pp_ld_s16(((_fp_rom + 392) + (u32)((((s32)(pp_ld_s8(0x80152744u))) - 2)) * 2u))));
                                                            (delta_dist = (f32)((pp_ld_f32(((0x80152818u + (u32)(index) * 952u) + 256 /*.distance*/)) - pp_ld_f32(((0x80152818u + (u32)(index2) * 952u) + 256 /*.distance*/)))));
                                                            if ((delta_dist < ((f32)((-150)))))
                                                                {
                                                                    (time_scale = (f32)(pp_func_800F92C8(((f32)((-150))), ((f32)((-300))), delta_dist, min_boost, max_boost)));
                                                                    (scale = (f32)(min_brake));
                                                                }
                                                            else
                                                                {
                                                                    (scale = (f32)(pp_func_800F92C8(((f32)((-150))), ((f32)(0)), delta_dist, min_brake, max_brake)));
                                                                    (time_scale = (f32)(min_boost));
                                                                }
                                                        }
                                                    else
                                                        {
                                                            (index2 = (s16)(pp_ld_s16(((_fp_rom + 392) + (u32)((((s32)(my_place)) - 1)) * 2u))));
                                                            (delta_dist = (f32)((pp_ld_f32(((0x80152818u + (u32)(index) * 952u) + 256 /*.distance*/)) - pp_ld_f32(((0x80152818u + (u32)(index2) * 952u) + 256 /*.distance*/)))));
                                                            (index2 = (s16)(pp_ld_s16(((_fp_rom + 392) + (u32)((((s32)(my_place)) + 1)) * 2u))));
                                                            (delta_dist2 = (f32)((pp_ld_f32(((0x80152818u + (u32)(index) * 952u) + 256 /*.distance*/)) - pp_ld_f32(((0x80152818u + (u32)(index2) * 952u) + 256 /*.distance*/)))));
                                                            if (((delta_dist > ((f32)((-150)))) && (delta_dist2 < ((f32)(150)))))
                                                                {
                                                                    (target_dist = (f32)((((delta_dist + delta_dist2)) / ((f32)(2)))));
                                                                    if ((target_dist < ((f32)(0))))
                                                                        {
                                                                            (time_scale = (f32)(pp_func_800F92C8((delta_dist - target_dist), ((f32)((-200))), delta_dist, min_boost, max_boost)));
                                                                            (scale = (f32)(min_brake));
                                                                        }
                                                                    else
                                                                        {
                                                                            (scale = (f32)(pp_func_800F92C8((delta_dist2 - target_dist), ((f32)(200)), delta_dist2, min_brake, max_brake)));
                                                                            (time_scale = (f32)(min_boost));
                                                                        }
                                                                }
                                                            else
                                                                {
                                                                    for (((i = (s16)(((s16)(0)))), (j = (s16)(((s16)(0))))); (((s32)(i)) < ((s32)(my_place))); (i++))
                                                                        {
                                                                            if ((((s32)(pp_ld_s8(((0x8014A250u + (u32)(pp_ld_s16(((_fp_rom + 392) + (u32)(i) * 2u))) * 2056u) + 1996 /*.drone_type*/)))) == 2))
                                                                                (j++);
                                                                        }
                                                                    for (((i = (s16)(my_place)), (k = (s16)(((s16)(0))))); (((s32)(i)) < ((s32)(pp_ld_s8(0x80152744u)))); (i++))
                                                                        {
                                                                            if ((((s32)(pp_ld_s8(((0x8014A250u + (u32)(pp_ld_s16(((_fp_rom + 392) + (u32)(i) * 2u))) * 2056u) + 1996 /*.drone_type*/)))) == 2))
                                                                                (k++);
                                                                        }
                                                                    if ((((s32)(j)) >= ((s32)(k))))
                                                                        {
                                                                            if ((delta_dist < ((f32)((-150)))))
                                                                                {
                                                                                    (time_scale = (f32)(pp_func_800F92C8(((f32)((-150))), ((f32)((-300))), delta_dist, min_boost, max_boost)));
                                                                                    (scale = (f32)(min_brake));
                                                                                }
                                                                            else
                                                                                {
                                                                                    (scale = (f32)(pp_func_800F92C8(((f32)((-150))), ((f32)(0)), delta_dist, min_brake, max_brake)));
                                                                                    (time_scale = (f32)(min_boost));
                                                                                }
                                                                        }
                                                                    else
                                                                        {
                                                                            if ((delta_dist2 < ((f32)(150))))
                                                                                {
                                                                                    (time_scale = (f32)(pp_func_800F92C8(((f32)(150)), ((f32)(0)), delta_dist2, min_boost, max_boost)));
                                                                                    (scale = (f32)(min_brake));
                                                                                }
                                                                            else
                                                                                {
                                                                                    (scale = (f32)(pp_func_800F92C8(((f32)(500)), ((f32)(150)), delta_dist2, max_brake, min_brake)));
                                                                                    (time_scale = (f32)(min_boost));
                                                                                }
                                                                        }
                                                                }
                                                        }
                                            }
                                        if ((((s32)(pp_ld_s8(0x8013FECBu))) || ((s32)(pp_ld_s8(0x80152718u)))))
                                            (time_scale = (f32)(min_boost));
                                        if ((((s32)(pp_ld_s8(0x80152015u))) && (((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16(((_fp_rom + 428) + (u32)((((s32)(num_humans)) - 1)) * 2u))) * 952u) + 238 /*.place*/)))) > ((s32)(pp_ld_s16(((_fp_rom + 376) + (u32)(index) * 2u)))))))
                                            {
                                                (scale = (f32)(min_brake));
                                                (time_scale = (f32)(min_boost));
                                            }
                                        (temp1 = (f32)(pp_ld_f32(((0x8014A250u + (u32)(index) * 2056u) + 2028 /*.drone_scale*/))));
                                        if ((temp1 > scale))
                                            {
                                                (temp1 = (f32)((f32)temp1 - (f32)(0x1.47ae140000000p-7f)));
                                                if ((temp1 < scale))
                                                    (temp1 = (f32)(scale));
                                            }
                                        else
                                            {
                                                (temp1 = (f32)((f32)temp1 + (f32)(0x1.47ae140000000p-7f)));
                                                if ((temp1 > scale))
                                                    (temp1 = (f32)(scale));
                                            }
                                        pp_st_f32(((0x8014A250u + (u32)(index) * 2056u) + 2028 /*.drone_scale*/), temp1);
                                        (temp1 = (f32)(pp_ld_f32(((0x8014A250u + (u32)(index) * 2056u) + 2032 /*.time_boost*/))));
                                        if ((temp1 > time_scale))
                                            {
                                                (temp1 = (f32)((f32)temp1 - (f32)(0x1.47ae140000000p-7f)));
                                                if ((temp1 < time_scale))
                                                    (temp1 = (f32)(time_scale));
                                            }
                                        else
                                            {
                                                (temp1 = (f32)((f32)temp1 + (f32)(0x1.47ae140000000p-7f)));
                                                if ((temp1 > time_scale))
                                                    (temp1 = (f32)(time_scale));
                                            }
                                        pp_st_f32(((0x8014A250u + (u32)(index) * 2056u) + 2032 /*.time_boost*/), temp1);
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_render_large_objects(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_render_large_objects();
    return r;
}
const PPPortInfo pp_info_render_large_objects = { "render_large_objects", 0x800F93A0u, "", 'v', 32, pp_thunk_render_large_objects, 'g' };
