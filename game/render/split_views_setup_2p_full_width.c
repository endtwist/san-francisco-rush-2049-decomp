/*
 * split_views_setup_2p_full_width — sets up the split-screen views for a given player count.
 *
 * Same job as split_views_setup_2p_narrow with a different layout for two players. With
 * count > 0 it stores the count at 0x80146204 and builds the views through
 * view_setup (0x800A5908): one full-screen view for 1 player; two full-width
 * views, top half and bottom half, for 2 players (field-of-view scale
 * 127/90); four quadrant views for 3 or 4 players (scales from 0x80123BDC..E8).
 * Each view gets a clip rectangle and an entry in the view table at 0x8017A510.
 * Returns the layout id at 0x8017A63C: 0 for one view, 1 for two, 2 for four.
 * The name does not describe it: no car is drawn.
 *
 * ROM: 0x800A6404 (2016 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

s32 split_views_setup_2p_full_width(s32 count);
void view_setup(s32 index, Vp16 *first, Rect16 *bounds, f32 horizontal, f32 vertical, f32 width, f32 height, f32 near_plane, f32 far_plane);

/* the ROM reads car 6's nav_seg_len for the field of view, one record past the last car: the float at 0x80154188 */
#define SCALE (fov_and_search_clock.fov)

/* Registers view `slot` in the view table: the view record and its clip rectangle. */
static void view_table_set(s32 slot, Vp16 *record, Rect16 *bounds)
{
    NAT_AT(view_projections, slot).first = record;
    NAT_AT(view_projections, slot).bounds = bounds;
}

/* Builds the views of the split screen for `count` players (1: the whole screen; 2: top and bottom halves, field of view scale 127/90; 3 or 4:
 * four quarters) through view_setup, sets each clip rectangle and the view table, and records the layout: 0 one view, 1 two, 2 four. Returns the
 * stored layout (unchanged when count <= 0). */
s32 split_views_setup_2p_full_width(s32 count)
{
    s32 width;
    s32 height;

    if (count > 0) {
        nviews = (u8)count;
        if (count == 1) {
            width = video.width;
            height = video.height;
            view_setup(0, &viewports[0], &view_rect_full, SCALE, 0.0f, (f32)width, (f32)height, (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2));
            view_rect_full.left = 0;
            view_rect_full.top = 0;
            view_table_set(0, &viewports[0], &view_rect_full);
            view_rect_full.right = (s16)video.width;
            view_rect_full.bottom = (s16)video.height;
            split_layout = 0;
        } else if (count == 2) {
            width = video.width;
            height = video.height;
            view_setup(0, &viewports[1], &view_rect_two_top, (SCALE * 127.0f) / 9.0e1f, 0.0f, (f32)width, (f32)pp_div_s32(height, 2), (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 4));
            height = video.height;
            width = video.width;
            view_rect_two_top.bottom = (s16)(pp_div_s32(height, 2) - 1);
            view_rect_two_top.right = (s16)width;
            view_rect_two_top.left = 0;
            view_rect_two_top.top = 0;
            view_table_set(0, &viewports[1], &view_rect_two_top);
            view_setup(1, &viewports[2], &view_rect_two_bottom, (SCALE * 127.0f) / 9.0e1f, 0.0f, (f32)width, (f32)pp_div_s32(height, 2), (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height * 3, 4));
            height = video.height;
            view_rect_two_bottom.top = (s16)(pp_div_s32(height, 2) + 1);
            view_rect_two_bottom.left = 0;
            view_table_set(1, &viewports[2], &view_rect_two_bottom);
            view_rect_two_bottom.bottom = (s16)height;
            view_rect_two_bottom.right = (s16)video.width;
            split_layout = 1;
        } else if (count == 3 || count == 4) {
            width = video.width;
            height = video.height;
            view_setup(0, &viewports[3], &view_rect_quad_tl, SCALE * quad_fov_scale_tl, 0.0f, (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width, 4) + 1), (f32)(pp_div_s32(height, 4) + 1));
            width = video.width;
            height = video.height;
            view_rect_quad_tl.bottom = (s16)(pp_div_s32(height, 2) - 1);
            view_rect_quad_tl.right = (s16)(pp_div_s32(width, 2) - 1);
            view_rect_quad_tl.left = 0;
            view_rect_quad_tl.top = 0;
            view_table_set(0, &viewports[3], &view_rect_quad_tl);
            view_setup(1, &viewports[4], &view_rect_quad_tr, SCALE * quad_fov_scale_tr, 0.0f, (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width * 3, 4) - 2), (f32)(pp_div_s32(height, 4) + 1));
            width = video.width;
            height = video.height;
            view_rect_quad_tr.bottom = (s16)(pp_div_s32(height, 2) - 1);
            view_rect_quad_tr.right = (s16)width;
            view_rect_quad_tr.left = (s16)(pp_div_s32(width, 2) + 1);
            view_rect_quad_tr.top = 0;
            view_table_set(1, &viewports[4], &view_rect_quad_tr);
            view_setup(2, &viewports[5], &view_rect_quad_bl, SCALE * quad_fov_scale_bl, 0.0f, (f32)pp_div_s32(width, 2), (f32)(pp_div_s32(height, 2) + 2), (f32)(pp_div_s32(width, 4) + 1), (f32)(pp_div_s32(height * 3, 4) + 2));
            height = video.height;
            width = video.width;
            view_rect_quad_bl.bottom = (s16)height;
            view_rect_quad_bl.right = (s16)(pp_div_s32(width, 2) - 1);
            view_rect_quad_bl.top = (s16)(pp_div_s32(height, 2) + 1);
            view_rect_quad_bl.left = 0;
            view_table_set(2, &viewports[5], &view_rect_quad_bl);
            view_setup(3, &viewports[6], &view_rect_quad_br, SCALE * quad_fov_scale_br, 0.0f, (f32)pp_div_s32(width, 2), (f32)(pp_div_s32(height, 2) + 2), (f32)(pp_div_s32(width * 3, 4) - 2), (f32)(pp_div_s32(height * 3, 4) + 2));
            width = video.width;
            height = video.height;
            view_rect_quad_br.top = (s16)(pp_div_s32(height, 2) + 1);
            view_rect_quad_br.left = (s16)(pp_div_s32(width, 2) + 1);
            view_table_set(3, &viewports[6], &view_rect_quad_br);
            view_rect_quad_br.right = (s16)width;
            view_rect_quad_br.bottom = (s16)height;
            split_layout = 2;
        }
    }
    return split_layout;
}

PPRet pp_thunk_split_views_setup_2p_full_width(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)split_views_setup_2p_full_width((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_split_views_setup_2p_full_width = { "split_views_setup_2p_full_width", 0x800A6404u, "i", 'i', 32, pp_thunk_split_views_setup_2p_full_width, 'g' };
