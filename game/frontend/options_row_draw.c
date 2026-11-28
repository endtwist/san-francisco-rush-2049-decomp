/*
 * options_row_draw — draws one row of the options menu.
 *
 * index is the row, x and y its position, label and value the strings. In list mode 1 the text colour comes from the row's slide angle
 * (options_nodes), otherwise the selected row gets colour 0x16. The menu shadow colours of text_defaults become the current text shadow. The label is
 * drawn at x - 105 and the value at x + 40.
 *
 * ROM: 0x8010A7A4 (300 bytes)
 */
#include "native/types.h"
#include "frontend/text_native.h"
#include "native/array_bounds.h"

void pp_options_row_draw(s32 index, s32 x, s32 y, const char *label, const char *value)
{
    s32 colour;
    s32 ry;

    if (options_menu.list_mode == 1) {
        /* the slide table has 32 rows */
        f32 angle = ARRAY_AT(options_nodes, index).ang;
        TextDefaults *shadow = &text_defaults;
        text_shadow.shadow_color_a = shadow->menu_shadow_a;
        text_shadow.shadow_color_b = shadow->menu_shadow_b;
        colour = angle < options_select_angle ? 1 : 0x16;
    } else {
        colour = index == options_cursor ? 0x16 : 1;
    }
    pp_text_color_set(colour);
    ry = (s16)y;
    pp_text_draw((s32)(s16)(x - 0x69), ry, (const u8 *)label);
    pp_text_draw((s32)(s16)(x + 0x28), ry, (const u8 *)value);
}
