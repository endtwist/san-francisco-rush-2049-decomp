/*
 * fill_color_set — stores the RDP fill colour word.
 *
 * Writes the 16-bit colour twice into the fill colour word, (color << 16) | color, the form the
 * RDP fill-colour command expects for a 16-bit frame buffer.
 *
 * ROM: 0x800A5560 (28 bytes)
 */
#include "native/types.h"

void pp_fill_color_set(u16 color);

void pp_fill_color_set(u16 color)
{
    clear_fill.fill_color_word = (u32)((color << 16) | color);
}
