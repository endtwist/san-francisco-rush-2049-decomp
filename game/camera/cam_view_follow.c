/*
 * cam_view_follow — per-view camera: points a view at a car and sets its lag.
 *
 * When a matrix is given it applies car_matrix_frame_scale. The lag factor view_follow_lag[slot] is 0 when the car's respawn state is non-negative,
 * otherwise 0.6 times the blend rear_view_blend[slot]; it is then scaled by 0.75, 0.6 or 0.5 for quality values (frame_ticks) 3, 4 and 5. The
 * view's smoothed eye moves toward its target and the view direction (the vector to the car) is normalised into the view's matrix.
 *
 * ROM: 0x800E8D50 (448 bytes)
 *
 * dc-direct: 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c
 */
#include "native/types.h"
#include "native/nat_bounds.h"

void car_matrix_frame_scale(const CarData *car, const f32 *vel, const f32 *mat);
void LookInDir(const f32 *dir, f32 (*m)[3]);
void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);

/* The camera of the view `object->view_slot` follows the car at `carpos`; `res` is an offset of the target. */
void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res)
{
    s32 slot = object->view_slot;
    View *view = &NAT_AT(views, slot);
    f32 *lag = &NAT_AT(view_follow_lag, slot);
    f32 dir[3];
    s32 i;

    if (matrix != NULL)
        car_matrix_frame_scale(object, carpos, matrix);
    if (NAT_AT(cars, object->pl_car).respawn >= 0) {
        *lag = 0.0f;
    } else {
        *lag = NAT_AT(rear_view_blend, slot).blend * 0.6f;
        if (frame_ticks == 3)
            *lag = *lag * 0.75f;
        else if (frame_ticks == 4)
            *lag = *lag * 0.6f;
        else if (frame_ticks == 5)
            *lag = *lag * 0.5f;
    }
    for (i = 0; i < 3; i++) {
        view->eye_smoothed[i] = view->eye_smoothed[i] * *lag + (carpos[i] + res[i]) * (1.0f - *lag);
        dir[i] = carpos[i] - view->eye_smoothed[i];
    }
    LookInDir(dir, (f32 (*)[3])view->right);
}
