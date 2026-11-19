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
#include "rom_calls.h"
#undef split_views_setup_2p_full_width   /* rom_calls.h names the registry call; this file defines the function */

s32 split_views_setup_2p_full_width(s32 count);

/* The view records of the table at 0x8011EA30 (16 bytes each, seven of them) are written by view_setup, which is not converted yet: it takes the
 * record's address. They have no native members, so the address is the table base plus 16 per view. */
static u32 view_record(s32 view)
{
    return 0x8011EA30u + 16u * (u32)nat_index(view, 7, __LINE__);
}

/* the ROM reads car 6's nav_seg_len for the field of view, one record past the last car: the float at 0x80154188 */
#define SCALE (unk_80154188.unk_0_f32)

/* the clip rectangle's address, as view_setup takes it: that of its first member (left) */
#define RECT(member) nat_map_n64(&split_view_bounds.member)

/* Registers view `slot` in the view table: the view record and its clip rectangle (addresses, as the table's two words hold them). */
static void view_table_set(s32 slot, u32 record, u32 bounds)
{
    NAT_AT(arr_8017A510, slot).first = record;
    NAT_AT(arr_8017A510, slot).bounds = bounds;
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
            view_setup(0, view_record(0), RECT(full_left), SCALE, 0.0f, (f32)width, (f32)height, (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2));
            split_view_bounds.full_left = 0;
            split_view_bounds.full_top = 0;
            view_table_set(0, view_record(0), RECT(full_left));
            split_view_bounds.full_right = (s16)video.width;
            split_view_bounds.full_bottom = (s16)video.height;
            split_layout = 0;
        } else if (count == 2) {
            width = video.width;
            height = video.height;
            view_setup(0, view_record(1), RECT(two_player_top_left), (SCALE * 127.0f) / 9.0e1f, 0.0f, (f32)width, (f32)pp_div_s32(height, 2), (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 4));
            height = video.height;
            width = video.width;
            split_view_bounds.two_player_top_bottom = (s16)(pp_div_s32(height, 2) - 1);
            split_view_bounds.two_player_top_right = (s16)width;
            split_view_bounds.two_player_top_left = 0;
            split_view_bounds.two_player_top_top = 0;
            view_table_set(0, view_record(1), RECT(two_player_top_left));
            view_setup(1, view_record(2), RECT(two_player_bottom_left), (SCALE * 127.0f) / 9.0e1f, 0.0f, (f32)width, (f32)pp_div_s32(height, 2), (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height * 3, 4));
            height = video.height;
            split_view_bounds.two_player_bottom_top = (s16)(pp_div_s32(height, 2) + 1);
            split_view_bounds.two_player_bottom_left = 0;
            view_table_set(1, view_record(2), RECT(two_player_bottom_left));
            split_view_bounds.two_player_bottom_bottom = (s16)height;
            split_view_bounds.two_player_bottom_right = (s16)video.width;
            split_layout = 1;
        } else if (count == 3 || count == 4) {
            width = video.width;
            height = video.height;
            view_setup(0, view_record(3), RECT(quad_top_left_left), SCALE * unk_80123BDC, 0.0f, (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width, 4) + 1), (f32)(pp_div_s32(height, 4) + 1));
            width = video.width;
            height = video.height;
            split_view_bounds.quad_top_left_bottom = (s16)(pp_div_s32(height, 2) - 1);
            split_view_bounds.quad_top_left_right = (s16)(pp_div_s32(width, 2) - 1);
            split_view_bounds.quad_top_left_left = 0;
            split_view_bounds.quad_top_left_top = 0;
            view_table_set(0, view_record(3), RECT(quad_top_left_left));
            view_setup(1, view_record(4), nat_map_n64(&split_quad_top_right_left), SCALE * unk_80123BE0, 0.0f, (f32)pp_div_s32(width, 2), (f32)pp_div_s32(height, 2), (f32)(pp_div_s32(width * 3, 4) - 2), (f32)(pp_div_s32(height, 4) + 1));
            width = video.width;
            height = video.height;
            split_view_bounds.quad_top_right_bottom = (s16)(pp_div_s32(height, 2) - 1);
            split_view_bounds.quad_top_right_right = (s16)width;
            split_quad_top_right_left = (s16)(pp_div_s32(width, 2) + 1);
            split_view_bounds.quad_top_right_top = 0;
            view_table_set(1, view_record(4), nat_map_n64(&split_quad_top_right_left));
            view_setup(2, view_record(5), RECT(quad_bottom_left_left), SCALE * unk_80123BE4, 0.0f, (f32)pp_div_s32(width, 2), (f32)(pp_div_s32(height, 2) + 2), (f32)(pp_div_s32(width, 4) + 1), (f32)(pp_div_s32(height * 3, 4) + 2));
            height = video.height;
            width = video.width;
            split_view_bounds.quad_bottom_left_bottom = (s16)height;
            split_view_bounds.quad_bottom_left_right = (s16)(pp_div_s32(width, 2) - 1);
            split_view_bounds.quad_bottom_left_top = (s16)(pp_div_s32(height, 2) + 1);
            split_view_bounds.quad_bottom_left_left = 0;
            view_table_set(2, view_record(5), RECT(quad_bottom_left_left));
            view_setup(3, view_record(6), RECT(quad_bottom_right_left), SCALE * unk_80123BE8, 0.0f, (f32)pp_div_s32(width, 2), (f32)(pp_div_s32(height, 2) + 2), (f32)(pp_div_s32(width * 3, 4) - 2), (f32)(pp_div_s32(height * 3, 4) + 2));
            width = video.width;
            height = video.height;
            split_view_bounds.quad_bottom_right_top = (s16)(pp_div_s32(height, 2) + 1);
            split_view_bounds.quad_bottom_right_left = (s16)(pp_div_s32(width, 2) + 1);
            view_table_set(3, view_record(6), RECT(quad_bottom_right_left));
            split_view_bounds.quad_bottom_right_right = (s16)width;
            split_view_bounds.quad_bottom_right_bottom = (s16)height;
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
