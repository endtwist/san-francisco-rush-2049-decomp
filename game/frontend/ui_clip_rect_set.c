/*
 * ui_clip_rect_set — sets the 2D clip rectangle.
 *
 * Stores left, top, right and bottom (0x8012E60C, 0x8012E668, 0x8012E610, 0x8012E674); a negative left or top becomes 0 and a negative right or bottom the screen
 * size minus one.
 *
 * ROM: 0x8008A3E4 (136 bytes)
 * Native: the clip rectangle is the four globals ui_clip_x0 / ui_clip_y0 / ui_clip_x1 / ui_clip_y1 (heap_types.spec) and the screen size video.width / video.height; the right and bottom limits are the screen size minus one.
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_ui_clip_rect_set(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

void pp_ui_clip_rect_set(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    s32 max_x = video.width - 1;
    s32 max_y = video.height - 1;

    ui_clip_x0 = arg0 < 0 ? 0 : arg0;
    ui_clip_y0 = arg1 < 0 ? 0 : arg1;
    ui_clip_x1 = max_x < arg2 ? max_x : arg2;
    ui_clip_y1 = max_y < arg3 ? max_y : arg3;
}
