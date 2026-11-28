/*
 * init_view3 — starts the chase camera of a view.
 *
 * Sets the car's view mode and saved view mode to 2 and the rear offsets chase_cam and chase_cam_axis to 5 and 20 in demo mode (HUD flag 8 of
 * gstate), otherwise to the track defaults.
 *
 * ROM: 0x800E9234 (148 bytes)
 */
#include "native/array_idx.h"
#include "native/types.h"

void init_view3(CarData *gc)
{
    s8 view;
    gc->saved_render_state = 2;
    view = gc->view_slot;
    gc->render_state = gc->saved_render_state;
    ARRAY_IDX(view, 4);
    if (gstate & 8) {
        chase_cam[view].offset_dir_scale = 5.0f;
        chase_cam_axis[view].offset_axis_scale = 20.0f;
    } else {
        chase_cam[view].offset_dir_scale = 3.0f;
        chase_cam_axis[view].offset_axis_scale = 16.0f;
    }
    view3_blend_skip[view] = 1;
}
