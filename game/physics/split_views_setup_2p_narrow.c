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
 * Native: the views are arr_8017A510[], their viewports viewports[1..6] (16 bytes each from 0x8011EA30) and clip rectangles entries of
 * view_rects (8 bytes each from 0x80149870; the layouts' rectangles are entries 0, 82, 86, 90, 93, 95, 97); the horizontal field of view is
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

/* clip rectangles of the layouts, as indices of view_rects (8 bytes each from 0x80149870) */
enum { RECT_FULL = 0, RECT_TWO_TOP = 82, RECT_TWO_BOTTOM = 86, RECT_QUAD_TL = 90, RECT_QUAD_TR = 93, RECT_QUAD_BL = 95, RECT_QUAD_BR = 97 };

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
            view_setup(0, nat_map_n64(&viewports[0]), nat_map_n64(&view_rects[RECT_FULL]), fov, 0.0f, (f32)width, (f32)height,
                       (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2));
            view_rects[RECT_FULL].left = 0;
            view_rects[RECT_FULL].top = 0;
            view_rects[RECT_FULL].right = (s16)video.width;
            view_rects[RECT_FULL].bottom = (s16)video.height;
            arr_8017A510[0].first = &viewports[0];
            arr_8017A510[0].bounds = &view_rects[RECT_FULL];
            split_layout = 0;
        } else if (players == 2) {
            width = video.width * 3;
            height = video.height;
            view_setup(0, nat_map_n64(&viewports[1]), nat_map_n64(&view_rects[RECT_TWO_TOP]), fov, 0.0f, (f32)pp_div_s32(width, 4), (f32)pp_div_s32(height, 2),
                       (f32)(pp_div_s32(width, 8) + 2), (f32)pp_div_s32(height, 4));
            width = video.width * 3;
            height = video.height;
            view_rects[RECT_TWO_TOP].left = 2;
            view_rects[RECT_TWO_TOP].top = 0;
            view_rects[RECT_TWO_TOP].right = (s16)(pp_div_s32(width, 4) + 2);
            view_rects[RECT_TWO_TOP].bottom = (s16)(pp_div_s32(height, 2) - 1);
            arr_8017A510[0].first = &viewports[1];
            arr_8017A510[0].bounds = &view_rects[RECT_TWO_TOP];
            view_setup(1, nat_map_n64(&viewports[2]), nat_map_n64(&view_rects[RECT_TWO_BOTTOM]), fov, 0.0f, (f32)pp_div_s32(width, 4), (f32)pp_div_s32(height, 2),
                       (f32)(pp_div_s32(width, 8) + 2), (f32)pp_div_s32(height * 3, 4));
            width = video.width * 3;
            height = video.height;
            view_rects[RECT_TWO_BOTTOM].left = 2;
            view_rects[RECT_TWO_BOTTOM].top = (s16)(pp_div_s32(height, 2) + 1);
            view_rects[RECT_TWO_BOTTOM].right = (s16)(pp_div_s32(width, 4) + 2);
            view_rects[RECT_TWO_BOTTOM].bottom = (s16)height;
            arr_8017A510[1].first = &viewports[2];
            arr_8017A510[1].bounds = &view_rects[RECT_TWO_BOTTOM];
            split_layout = 1;
        } else if (players == 3 || players == 4) {
            width = video.width;
            height = video.height;
            view_setup(0, nat_map_n64(&viewports[3]), nat_map_n64(&view_rects[RECT_QUAD_TL]), fov * k_split_views.narrow_quad_fov_scale[0], 0.0f,
                       (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width, 4) + 1), (f32)(pp_div_s32(height, 4) + 1));
            width = video.width;
            height = video.height;
            view_rects[RECT_QUAD_TL].left = 0;
            view_rects[RECT_QUAD_TL].top = 0;
            view_rects[RECT_QUAD_TL].right = (s16)(pp_div_s32(width, 2) - 1);
            view_rects[RECT_QUAD_TL].bottom = (s16)(pp_div_s32(height, 2) - 1);
            arr_8017A510[0].first = &viewports[3];
            arr_8017A510[0].bounds = &view_rects[RECT_QUAD_TL];
            view_setup(1, nat_map_n64(&viewports[4]), nat_map_n64(&view_rects[RECT_QUAD_TR]), fov * k_split_views.narrow_quad_fov_scale[1], 0.0f,
                       (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width * 3, 4) - 2), (f32)(pp_div_s32(height, 4) + 1));
            width = video.width;
            height = video.height;
            view_rects[RECT_QUAD_TR].left = (s16)(pp_div_s32(width, 2) + 1);
            view_rects[RECT_QUAD_TR].top = 0;
            view_rects[RECT_QUAD_TR].right = (s16)width;
            view_rects[RECT_QUAD_TR].bottom = (s16)(pp_div_s32(height, 2) - 1);
            arr_8017A510[1].first = &viewports[4];
            arr_8017A510[1].bounds = &view_rects[RECT_QUAD_TR];
            view_setup(2, nat_map_n64(&viewports[5]), nat_map_n64(&view_rects[RECT_QUAD_BL]), fov * k_split_views.narrow_quad_fov_scale[2], 0.0f,
                       (f32)pp_div_s32(width, 2), (f32)(pp_div_s32(height, 2) + 2), (f32)(pp_div_s32(width, 4) + 1), (f32)(pp_div_s32(height * 3, 4) + 2));
            width = video.width;
            height = video.height;
            view_rects[RECT_QUAD_BL].left = 0;
            view_rects[RECT_QUAD_BL].top = (s16)(pp_div_s32(height, 2) + 1);
            view_rects[RECT_QUAD_BL].right = (s16)(pp_div_s32(width, 2) - 1);
            view_rects[RECT_QUAD_BL].bottom = (s16)height;
            arr_8017A510[2].first = &viewports[5];
            arr_8017A510[2].bounds = &view_rects[RECT_QUAD_BL];
            view_setup(3, nat_map_n64(&viewports[6]), nat_map_n64(&view_rects[RECT_QUAD_BR]), fov * k_split_views.narrow_quad_fov_scale[3], 0.0f,
                       (f32)pp_div_s32(width, 2), (f32)(pp_div_s32(height, 2) + 2), (f32)(pp_div_s32(width * 3, 4) - 2), (f32)(pp_div_s32(height * 3, 4) + 2));
            width = video.width;
            height = video.height;
            view_rects[RECT_QUAD_BR].left = (s16)(pp_div_s32(width, 2) + 1);
            view_rects[RECT_QUAD_BR].top = (s16)(pp_div_s32(height, 2) + 1);
            view_rects[RECT_QUAD_BR].right = (s16)width;
            view_rects[RECT_QUAD_BR].bottom = (s16)height;
            arr_8017A510[3].first = &viewports[6];
            arr_8017A510[3].bounds = &view_rects[RECT_QUAD_BR];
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
