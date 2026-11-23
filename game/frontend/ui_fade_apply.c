/*
 * ui_fade_apply — applies the screen fade value to the 2D palette.
 *
 * Stores arg0 in the alpha of the fade colour (ui_fill_alpha.fill_alpha, clearing the cached palette image ui_palette_img when it changed), sets the
 * palette from the fade colour (ui_palette_fade_set) and sets 2D draw flag 0x20.
 *
 * ROM: 0x8008A38C (88 bytes)
 */
#include "native/types.h"
#include "frontend/text_native.h"

void pp_ui_fade_apply(u16 arg0)
{
    if (ui_fill_alpha.fill_alpha != arg0) {
        ui_fill_alpha.fill_alpha = (u8)arg0;
        ui_palette_img = NULL;
    }
    pp_ui_palette_fade_set();
    pp_ui_draw_flags_set(32);
}
