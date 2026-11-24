/*
 * text_style_defaults — resets a text style record to its defaults.
 *
 * Sets the colour (a big-endian word) to 230, 230, 230, 255, amount to -1.0, x and y to 0, and bank, mode and variant to -1.
 *
 * ROM: 0x800B6748 (64 bytes)
 */
#include "native/types.h"

void pp_text_style_defaults(u32 *rgba, f32 *amount, s16 *x, s16 *y, s8 *bank, s8 *mode, s8 *variant)
{
    *rgba = 0xE6E6E6FFu;   /* 230, 230, 230, 255 */
    *amount = -1.0f;
    *x = 0;
    *y = 0;
    *bank = -1;
    *mode = -1;
    *variant = -1;
}
