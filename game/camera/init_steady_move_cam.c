/*
 * init_steady_move_cam — starts the steady-move camera.
 *
 * Picks a start point ahead of the car (80 along the third matrix row and 20 along the first, raised by 5) and calls steady_move_cam with the
 * Initialize mode, which leaves the point as the offset from the car. The orientation operand is a zeroed matrix (the Initialize mode does not read
 * it) and there is no profile chain to hand it.
 *
 * ROM: 0x800FAD50 (144 bytes)
 *
 */
#include "native/types.h"
#include "native/profile_types.h"

void steady_move_cam(s16 mode, CarData *car, f32 *pos, const f32 *uvs, const ProfileOwner *owner);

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
