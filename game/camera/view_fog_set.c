/*
 * view_fog_set — sets a view's fog settings.
 *
 * Sets the fog range and colour of view_projections[view] and packs the colour as an RGBA5551 fill word (clear_fill.fill_color_word).
 *
 * ROM: 0x800A7480 (136 bytes)
 */
#include "native/array_idx.h"
#include "native/types.h"

void view_fog_set(s16 near_clip, s16 far_clip, s8 red, s8 green, u8 blue, u8 alpha, s32 view)
{
    s32 color;
    ViewDesc *v = &view_projections[ARRAY_IDX(view, 4)];
    v->near_clip = (u16)near_clip;
    v->far_clip = (u16)far_clip;
    v->red = (u8)red;
    v->green = (u8)green;
    v->blue = blue;
    v->alpha = alpha;
    color = (((red << 8) & 63488) | ((green * 8) & 1984) | ((blue >> 2) & 62) | 1) & 65535;
    clear_fill.fill_color_word = (u32)((color << 16) | color);
}
