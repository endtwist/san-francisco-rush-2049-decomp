/*
 * options_row_draw — draws one row of the options menu.
 *
 * index is the row, x and y its position, label and value the strings. The text colour comes from the row's slide angle (0x8011650C table) when the list mode 0x80116D0C is 1, otherwise the selected
 * row (0x80116D9C) gets colour 0x16. The shadow colours are copied from the words at 0x801146BC / 0x801146C0 to 0x80118E28 / 0x80118E2C. The label is drawn at x - 105 and the value at x + 40.
 *
 * ROM: 0x8010A7A4 (300 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
void pp_text_color_set(s32 mode);
void pp_text_draw(s16 x, s16 y, const u8 *object);

void pp_options_row_draw(s32 index, s32 x, s32 y, const char *label, const char *value);

/* options_row_draw @ 0x8010A7A4: hand decompiled (wave2/loop) */
void pp_options_row_draw(s32 index, s32 x, s32 y, const char *label, const char *value)
{
    s32 colour;
    s32 ry;

    if (options_menu.list_mode == 1) {
        /* the slide table has 32 rows (0x8011650C, stride 64) */
        f32 angle = options_nodes[nat_idx(index, 32)].ang;
        TextDefaults *shadow = &text_defaults;
        text_shadow.shadow_color_a = shadow->menu_shadow_a;
        text_shadow.shadow_color_b = shadow->menu_shadow_b;
        colour = angle < options_select_angle ? 1 : 0x16;
    } else {
        colour = index == cursor_116D9C ? 0x16 : 1;
    }
    pp_text_color_set(colour);
    ry = (s16)y;
    pp_text_draw((s32)(s16)(x - 0x69), ry, label);
    pp_text_draw((s32)(s16)(x + 0x28), ry, value);
}

PPRet pp_thunk_options_row_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_options_row_draw((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (const char *)nat_map_host(a[3].v.i), (const char *)nat_map_host(a[4].v.i));
    return r;
}
const PPPortInfo pp_info_options_row_draw = { "options_row_draw", 0x8010A7A4u, "iiiii", 'v', 32, pp_thunk_options_row_draw, 'o' };
