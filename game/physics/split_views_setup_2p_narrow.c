/*
 * split_views_setup_2p_narrow — sets up the split-screen views for a given player count.
 *
 * With players > 0 it stores the count at 0x80146204 and builds the views:
 * one full-screen view for 1 player; two views of three quarters of the
 * screen width stacked top and bottom for 2 players; four quadrant views for
 * 3 or 4 players (a field-of-view scale per quadrant from 0x80123BEC..F8).
 * Each view is made by view_setup (0x800A5908) and gets a clip rectangle and
 * an entry in the view table at 0x8017A510 (72 bytes each). Returns the layout
 * id kept at 0x8017A63C: 0 for one view, 1 for two, 2 for four. The name does
 * not describe it: no wheels are drawn.
 *
 * ROM: 0x800A6BE4 (2072 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_split_views_setup_2p_narrow(s32 players);

/* split_views_setup_2p_narrow @ 0x800A6BE4 */
s32 pp_split_views_setup_2p_narrow(s32 players)
{
    {
        s32 width;
        s32 height;
        if (players > 0)
            {
                pp_st_s8(0x80146204u, (s8)players);
                if (players == 1)
                    {
                        width = LD(g_video.width);
                        height = LD(g_video.height);
                        view_setup(0, 0x8011EA30u, 0x80149870u, LD(game_car, 6, nav_seg_len), 0.0f, (f32)width, (f32)height, (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2));
                        ST(split_view_bounds.full.left, 0);
                        ST(split_view_bounds.full.top, 0);
                        ST(split_view_bounds.full.right, (s16)LD(g_video.width));
                        ST(split_view_bounds.full.bottom, (s16)LD(g_video.height));
                        ST(arr_8017A510, 0, first, 0x8011EA30u);
                        pp_st_u32(0x8017A510u + 0 * 72u + 4 /*ViewConfig.clip*/, 0x80149870u);
                        pp_st_s8(0x8017A63Cu, 0);
                    }
                else
                    if (players == 2)
                        {
                            width = LD(g_video.width) * 3;
                            height = LD(g_video.height);
                            view_setup(0, 0x8011EA40u, 0x80149B00u, LD(game_car, 6, nav_seg_len), 0.0f, (f32)pp_div_s32(width, 4), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width, 8) + 2), (f32)pp_div_s32(height, 4));
                            width = LD(g_video.width) * 3;
                            height = LD(g_video.height);
                            ST(split_view_bounds.two_player_top.left, 2);
                            ST(split_view_bounds.two_player_top.top, 0);
                            ST(split_view_bounds.two_player_top.right, (s16)(pp_div_s32(width, 4) + 2));
                            ST(split_view_bounds.two_player_top.bottom, (s16)(pp_div_s32(height, 2) - 1));
                            ST(arr_8017A510, 0, first, 0x8011EA40u);
                            pp_st_u32(0x8017A510u + 0 * 72u + 4 /*ViewConfig.clip*/, 0x80149B00u);
                            view_setup(1, 0x8011EA50u, 0x80149B20u, LD(game_car, 6, nav_seg_len), 0.0f, (f32)pp_div_s32(width, 4), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width, 8) + 2), (f32)pp_div_s32(height * 3, 4));
                            width = LD(g_video.width) * 3;
                            height = LD(g_video.height);
                            ST(split_view_bounds.two_player_bottom.left, 2);
                            ST(split_view_bounds.two_player_bottom.top, (s16)(pp_div_s32(height, 2) + 1));
                            ST(split_view_bounds.two_player_bottom.right, (s16)(pp_div_s32(width, 4) + 2));
                            ST(split_view_bounds.two_player_bottom.bottom, (s16)height);
                            ST(arr_8017A510, 1, first, 0x8011EA50u);
                            pp_st_u32(0x8017A510u + 1 * 72u + 4 /*ViewConfig.clip*/, 0x80149B20u);
                            pp_st_s8(0x8017A63Cu, 1);
                        }
                    else
                        if (players == 3 || players == 4)
                            {
                                width = LD(g_video.width);
                                height = LD(g_video.height);
                                view_setup(0, 0x8011EA60u, 0x80149B40u, LD(game_car, 6, nav_seg_len) * LD(k_split_views.narrow_quad_fov_scale[0]), 0.0f, (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width, 4) + 1), (f32)(pp_div_s32(height, 4) + 1));
                                width = LD(g_video.width);
                                height = LD(g_video.height);
                                ST(split_view_bounds.quad_top_left.left, 0);
                                ST(split_view_bounds.quad_top_left.top, 0);
                                ST(split_view_bounds.quad_top_left.right, (s16)(pp_div_s32(width, 2) - 1));
                                ST(split_view_bounds.quad_top_left.bottom, (s16)(pp_div_s32(height, 2) - 1));
                                ST(arr_8017A510, 0, first, 0x8011EA60u);
                                pp_st_u32(0x8017A510u + 0 * 72u + 4 /*ViewConfig.clip*/, 0x80149B40u);
                                view_setup(1, 0x8011EA70u, 0x80149B58u, LD(game_car, 6, nav_seg_len) * LD(k_split_views.narrow_quad_fov_scale[1]), 0.0f, (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width * 3, 4) - 2), (f32)(pp_div_s32(height, 4) + 1));
                                width = LD(g_video.width);
                                height = LD(g_video.height);
                                pp_st_s16(0x80149B58u + 0 /*ClipRect.left*/, (s16)(pp_div_s32(width, 2) + 1));
                                ST(split_view_bounds.quad_top_right.top, 0);
                                ST(split_view_bounds.quad_top_right.right, (s16)width);
                                ST(split_view_bounds.quad_top_right.bottom, (s16)(pp_div_s32(height, 2) - 1));
                                ST(arr_8017A510, 1, first, 0x8011EA70u);
                                pp_st_u32(0x8017A510u + 1 * 72u + 4 /*ViewConfig.clip*/, 0x80149B58u);
                                view_setup(2, 0x8011EA80u, 0x80149B68u, LD(game_car, 6, nav_seg_len) * LD(k_split_views.narrow_quad_fov_scale[2]), 0.0f, (f32)pp_div_s32(width, 2), (f32)(pp_div_s32(height, 2) + 2), (f32)(pp_div_s32(width, 4) + 1), (f32)(pp_div_s32(height * 3, 4) + 2));
                                width = LD(g_video.width);
                                height = LD(g_video.height);
                                ST(split_view_bounds.quad_bottom_left.left, 0);
                                ST(split_view_bounds.quad_bottom_left.top, (s16)(pp_div_s32(height, 2) + 1));
                                ST(split_view_bounds.quad_bottom_left.right, (s16)(pp_div_s32(width, 2) - 1));
                                ST(split_view_bounds.quad_bottom_left.bottom, (s16)height);
                                ST(arr_8017A510, 2, first, 0x8011EA80u);
                                pp_st_u32(0x8017A510u + 2 * 72u + 4 /*ViewConfig.clip*/, 0x80149B68u);
                                view_setup(3, 0x8011EA90u, 0x80149B78u, LD(game_car, 6, nav_seg_len) * LD(k_split_views.narrow_quad_fov_scale[3]), 0.0f, (f32)pp_div_s32(width, 2), (f32)(pp_div_s32(height, 2) + 2), (f32)(pp_div_s32(width * 3, 4) - 2), (f32)(pp_div_s32(height * 3, 4) + 2));
                                width = LD(g_video.width);
                                height = LD(g_video.height);
                                ST(split_view_bounds.quad_bottom_right.left, (s16)(pp_div_s32(width, 2) + 1));
                                ST(split_view_bounds.quad_bottom_right.top, (s16)(pp_div_s32(height, 2) + 1));
                                ST(split_view_bounds.quad_bottom_right.right, (s16)width);
                                ST(split_view_bounds.quad_bottom_right.bottom, (s16)height);
                                ST(arr_8017A510, 3, first, 0x8011EA90u);
                                pp_st_u32(0x8017A510u + 3 * 72u + 4 /*ViewConfig.clip*/, 0x80149B78u);
                                pp_st_s8(0x8017A63Cu, 2);
                            }
            }
        return pp_ld_s8(0x8017A63Cu);
    }
}

PPRet pp_thunk_split_views_setup_2p_narrow(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_split_views_setup_2p_narrow((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_split_views_setup_2p_narrow = { "split_views_setup_2p_narrow", 0x800A6BE4u, "i", 'i', 32, pp_thunk_split_views_setup_2p_narrow, 'g' };
