/*
 * init_steady_move_cam — starts the steady-move camera.
 *
 * Picks a start point ahead of the car (80 along the third matrix row and 20 along the first, raised by 5) and calls steady_move_cam with the
 * Initialize mode, which leaves the point as the offset from the car. The orientation operand is a zeroed matrix (the Initialize mode does not read
 * it) and there is no profile chain to hand it.
 *
 * ROM: 0x800FAD50 (144 bytes)
 *
 * dc-direct: 0x800E95DC=camera/steady_move_cam.c, 0x800E8D50=camera/cam_view_follow.c, 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c, 0x800A61B0=math/mat3_mul_vec3.c, 0x8009E820=math/vec3_mul_mat3.c, 0x800CFDEC=math/interpolate.c, 0x800E9234=camera/init_view3.c, 0x800CDE38=save/profile_view_get.c
 */
#include "native/types.h"
#include "native/profile_types.h"

void steady_move_cam(s16 mode, CarData *car, f32 *pos, const f32 *uvs, const ProfileOwner *owner);
void init_steady_move_cam(CarData *car);

/* The start point is 80 ahead of the car along the third matrix row and 20 along the first, raised by 5. */
void init_steady_move_cam(CarData *car)
{
    f32 pos[3];
    f32 uvs[9] = { 0 };

    pos[0] = (car->pos[0] + car->matrix[6] * 80.0f) + car->matrix[0] * 20.0f;
    pos[1] = car->pos[1] + 5.0f;
    pos[2] = (car->pos[2] + car->matrix[8] * 80.0f) + car->matrix[2] * 20.0f;
    steady_move_cam(0, car, pos, uvs, NULL);
}
