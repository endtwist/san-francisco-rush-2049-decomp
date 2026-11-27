/*
 * options_hud_list_draw — draws the list of HUD options.
 *
 * Draws the title centred on the projected list anchor (options_nodes[31]) and one row per HUD option (PLAYER ARROWS, LAP TIMES, TRACK MAP, RADAR and
 * so on) with its value, using depth 0 and justify (0, 1). Rows turned away from the viewer or faded out are skipped.
 *
 * ROM: 0x8010A8D0 (1500 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "frontend/options_rows.h"
#include "native/lang_table.h"
#include "native/nat_stage.h"
#include "native/nat_locks.h"
#include "frontend/text_native.h"
void pp_options_row_draw(s32 index, s32 x, s32 y, const char *label, const char *value);
void pp_view_records_reset_all(void);
void pp_text_shadow_set(u32 first, u32 second);

void (title_pos_calc)(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);

/* the first view record is the projection title_pos_calc takes: nine matrix floats and the position, contiguous */
_Static_assert(offsetof(View, eye) == offsetof(View, orientation) + 9 * sizeof(f32), "View.orientation and View.eye are twelve consecutive floats");

/* the position of one list row (or of the list anchor) on the screen: the x and y of title_pos_calc */
static void row_pos(const f32 *node, s16 xy[2])
{
    (title_pos_calc)(0, node, views[0].orientation, NULL, xy);
}

/* Draws the title and one row per HUD option (14 rows of the slide list options_nodes; the anchor is row 31). */
void pp_options_hud_list_draw(void)
{
    s32 index;
    s32 x;
    s32 y;
    s16 xy[2];
    const u8 *label;

    pp_text_depth_set(0.0f);
    justify_v = 1;
    justify = 0;
    pp_text_depth_set(3.232e4f);
    row_pos(options_nodes[31].pos, xy);
    x = xy[0];
    y = xy[1];
    nat_font_set_locked(13);
    pp_text_color_set(1);
    label = lang_table_string(lang_text.strs, 50 * 4u);
    pp_text_draw((s16)((u32)x - ((u32)pp_text_width(label, (s16)-1) >> 1)), (s16)y, label);
    nat_font_set_locked(11);
    for (index = 0; index < 14; index++) {
        const OptionsNode *row = &options_nodes[index];

        if ((row->ang > 0.6981317f && row->ang < 2.443461f) || row->alpha == 0)
            continue;
        screen_fade_set((f32)row->alpha);
        pp_text_depth_set(32384.0f);
        row_pos(row->pos, xy);
        x = xy[0] + 50;
        y = xy[1];
        pp_options_row_draw(index, x, y, options_row_label(index), options_row_value(index));
    }
    pp_view_records_reset_all();
    justify_v = 3;
    justify = 0;
    screen_fade_set(-1.0f);
    pp_text_shadow_set(text_defaults.menu_shadow_a, text_defaults.menu_shadow_b);
    pp_text_depth_set(-1.0f);
}
