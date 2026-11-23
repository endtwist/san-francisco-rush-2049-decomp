/*
 * set_text_rgba — sets the current text colour.
 *
 * When the four bytes (r, g, b, a) differ from text.color, stores the new colour and clears ui_palette_img, so the next draw loads the palette again.
 *
 * ROM: 0x800B7360 (132 bytes)
 */
#include "native/types.h"

void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d)
{
    u32 rgba = ((u32)a << 24) | ((u32)b << 16) | ((u32)c << 8) | d;
    if (rgba != text.color) {
        text.color = rgba;
        ui_palette_img = NULL;
    }
}
