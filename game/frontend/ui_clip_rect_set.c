/*
 * ui_clip_rect_set — sets the 2D clip rectangle.
 *
 * Stores left, top, right and bottom in ui_clip_x0, ui_clip_y0, ui_clip_x1 and ui_clip_y1; a negative left or top becomes 0 and a right or bottom
 * beyond the screen is limited to the screen size minus one.
 *
 * ROM: 0x8008A3E4 (136 bytes)
 */
#include "native/types.h"

void pp_ui_clip_rect_set(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    s32 max_x = video.width - 1;
    s32 max_y = video.height - 1;

    ui_clip_x0 = arg0 < 0 ? 0 : arg0;
    ui_clip_y0 = arg1 < 0 ? 0 : arg1;
    ui_clip_x1 = max_x < arg2 ? max_x : arg2;
    ui_clip_y1 = max_y < arg3 ? max_y : arg3;
}
