/*
 * fill_color_set — stores the RDP fill colour word.
 *
 * Writes the 16-bit colour twice into the word at 0x80124FC8, (color << 16) | color,
 * the form the RDP fill-colour command expects for a 16-bit frame buffer.
 *
 * ROM: 0x800A5560 (28 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_fill_color_set(u16 color);

/* fill_color_set @ 0x800A5560 */
void pp_fill_color_set(u16 color)
{
    {
        ST(g_gfx.fill_color_word, (u32)((color << 16) | color));
    }
}
