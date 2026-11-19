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
 * Native: the views are arr_8017A510[], their viewports viewports[1..6] (16 bytes each from 0x8011EA30) and clip rectangles the
 * roots view_rect_full / _two_top / _two_bottom / _quad_tl / _tr / _bl / _br (Rect16 at 0x80149870, B00, B20, B40, B58, B68, B78); the horizontal field of view is
 * the float word the model holds as unk_80154188.unk_0; view_setup is a port reached through the registry (the addresses of the
 * records come from the address map).
 *
 * ROM: 0x800A6BE4 (2072 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef split_views_setup_2p_narrow   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_bits.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"


s32 split_views_setup_2p_narrow(s32 players);

/* split_views_setup_2p_narrow @ 0x800A6BE4 */
s32 split_views_setup_2p_narrow(s32 players)
{
    s32 width;
    s32 height;
    /* the horizontal field of view: the float word the model holds as unk_80154188.unk_0 (CarData element 6, nav_seg_len) */
    f32 fov = nat_bits_f32(unk_80154188.unk_0);

    if (players > 0) {
        nviews = (u8)players;
        if (players == 1) {
            width = video.width;
            height = video.height;
            view_setup(0, nat_map_n64(&viewports[0]), nat_map_n64(&view_rect_full), fov, 0.0f, (f32)width, (f32)height,
                       (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2));
            view_rect_full.left = 0;
            view_rect_full.top = 0;
            view_rect_full.right = (s16)video.width;
            view_rect_full.bottom = (s16)video.height;
            arr_8017A510[0].first = &viewports[0];
            arr_8017A510[0].bounds = &view_rect_full;
            split_layout = 0;
        } else if (players == 2) {
            width = video.width * 3;
            height = video.height;
            view_setup(0, nat_map_n64(&viewports[1]), nat_map_n64(&view_rect_two_top), fov, 0.0f, (f32)pp_div_s32(width, 4), (f32)pp_div_s32(height, 2),
                       (f32)(pp_div_s32(width, 8) + 2), (f32)pp_div_s32(height, 4));
            width = video.width * 3;
            height = video.height;
            view_rect_two_top.left = 2;
            view_rect_two_top.top = 0;
            view_rect_two_top.right = (s16)(pp_div_s32(width, 4) + 2);
            view_rect_two_top.bottom = (s16)(pp_div_s32(height, 2) - 1);
            arr_8017A510[0].first = &viewports[1];
            arr_8017A510[0].bounds = &view_rect_two_top;
            view_setup(1, nat_map_n64(&viewports[2]), nat_map_n64(&view_rect_two_bottom), fov, 0.0f, (f32)pp_div_s32(width, 4), (f32)pp_div_s32(height, 2),
                       (f32)(pp_div_s32(width, 8) + 2), (f32)pp_div_s32(height * 3, 4));
            width = video.width * 3;
            height = video.height;
            view_rect_two_bottom.left = 2;
            view_rect_two_bottom.top = (s16)(pp_div_s32(height, 2) + 1);
            view_rect_two_bottom.right = (s16)(pp_div_s32(width, 4) + 2);
            view_rect_two_bottom.bottom = (s16)height;
            arr_8017A510[1].first = &viewports[2];
            arr_8017A510[1].bounds = &view_rect_two_bottom;
            split_layout = 1;
        } else if (players == 3 || players == 4) {
            width = video.width;
            height = video.height;
            view_setup(0, nat_map_n64(&viewports[3]), nat_map_n64(&view_rect_quad_tl), fov * k_split_views.narrow_quad_fov_scale[0], 0.0f,
                       (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width, 4) + 1), (f32)(pp_div_s32(height, 4) + 1));
            width = video.width;
            height = video.height;
            view_rect_quad_tl.left = 0;
            view_rect_quad_tl.top = 0;
            view_rect_quad_tl.right = (s16)(pp_div_s32(width, 2) - 1);
            view_rect_quad_tl.bottom = (s16)(pp_div_s32(height, 2) - 1);
            arr_8017A510[0].first = &viewports[3];
            arr_8017A510[0].bounds = &view_rect_quad_tl;
            view_setup(1, nat_map_n64(&viewports[4]), nat_map_n64(&view_rect_quad_tr), fov * k_split_views.narrow_quad_fov_scale[1], 0.0f,
                       (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width * 3, 4) - 2), (f32)(pp_div_s32(height, 4) + 1));
            width = video.width;
            height = video.height;
            view_rect_quad_tr.left = (s16)(pp_div_s32(width, 2) + 1);
            view_rect_quad_tr.top = 0;
            view_rect_quad_tr.right = (s16)width;
            view_rect_quad_tr.bottom = (s16)(pp_div_s32(height, 2) - 1);
            arr_8017A510[1].first = &viewports[4];
            arr_8017A510[1].bounds = &view_rect_quad_tr;
            view_setup(2, nat_map_n64(&viewports[5]), nat_map_n64(&view_rect_quad_bl), fov * k_split_views.narrow_quad_fov_scale[2], 0.0f,
                       (f32)pp_div_s32(width, 2), (f32)(pp_div_s32(height, 2) + 2), (f32)(pp_div_s32(width, 4) + 1), (f32)(pp_div_s32(height * 3, 4) + 2));
            width = video.width;
            height = video.height;
            view_rect_quad_bl.left = 0;
            view_rect_quad_bl.top = (s16)(pp_div_s32(height, 2) + 1);
            view_rect_quad_bl.right = (s16)(pp_div_s32(width, 2) - 1);
            view_rect_quad_bl.bottom = (s16)height;
            arr_8017A510[2].first = &viewports[5];
            arr_8017A510[2].bounds = &view_rect_quad_bl;
            view_setup(3, nat_map_n64(&viewports[6]), nat_map_n64(&view_rect_quad_br), fov * k_split_views.narrow_quad_fov_scale[3], 0.0f,
                       (f32)pp_div_s32(width, 2), (f32)(pp_div_s32(height, 2) + 2), (f32)(pp_div_s32(width * 3, 4) - 2), (f32)(pp_div_s32(height * 3, 4) + 2));
            width = video.width;
            height = video.height;
            view_rect_quad_br.left = (s16)(pp_div_s32(width, 2) + 1);
            view_rect_quad_br.top = (s16)(pp_div_s32(height, 2) + 1);
            view_rect_quad_br.right = (s16)width;
            view_rect_quad_br.bottom = (s16)height;
            arr_8017A510[3].first = &viewports[6];
            arr_8017A510[3].bounds = &view_rect_quad_br;
            split_layout = 2;
        }
    }
    return split_layout;
}

PPRet pp_thunk_split_views_setup_2p_narrow(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)split_views_setup_2p_narrow((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_split_views_setup_2p_narrow = { "split_views_setup_2p_narrow", 0x800A6BE4u, "i", 'i', 32, pp_thunk_split_views_setup_2p_narrow, 'g' };
