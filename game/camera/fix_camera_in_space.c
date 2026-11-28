/*
 * fix_camera_in_space — camera view 6, a camera fixed at a point.
 *
 * For modes 0 and 1 it stores the camera position in fixed_camera_pos[view]; otherwise it points the camera at the car from that fixed point.
 *
 * ROM: 0x800E9C70 (444 bytes)
 *
 */
#include "native/types.h"
#include "native/array_bounds.h"

void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);

/* Mode 0 and 1 fix the camera of the view at `carpos` (mode 1 keeps the distance rule below), any other mode
 * points it from there at the car at `carpos`. */
void fix_camera_in_space(s16 mode, const CarData *object, const f32 *carpos, const f32 *matrix)
{
    s8 slot = object->view_slot;
    fixed_camera_pos_t *fixed = &ARRAY_AT(fixed_camera_pos, slot);
    f32 offset[3];
    f32 length;
    f32 factor;

    if (mode == 0) {
        ARRAY_AT(fixed_cam_distance_rule, slot) = 0;
        fixed->x = carpos[0];
        fixed->y = carpos[1];
        fixed->z = carpos[2];
        return;
    }
    if (mode == 1) {
        ARRAY_AT(fixed_cam_distance_rule, slot) = 1;
        fixed->x = carpos[0];
        fixed->y = carpos[1];
        fixed->z = carpos[2];
        return;
    }
    offset[0] = fixed->x - carpos[0];
    offset[1] = fixed->y - carpos[1];
    offset[2] = fixed->z - carpos[2];
    ARRAY_AT(rear_view_blend, slot).blend = 0.0f;
    if (ARRAY_AT(fixed_cam_distance_rule, slot) != 0) {
        length = sqrtf((offset[0] * offset[0] + offset[1] * offset[1]) + offset[2] * offset[2]);
        if (length != 0.0f) {
            factor = ((length - 50.0f) * fixed_cam_distance_gain + 20.0f) / length;
            offset[0] = offset[0] * factor;
            offset[1] = offset[1] * factor;
            offset[2] = offset[2] * factor;
        }
    }
    cam_view_follow(object, carpos, matrix, offset);
}
