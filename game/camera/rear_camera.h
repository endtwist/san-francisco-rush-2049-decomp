/*
 * rear_camera.h -- update_rear_camera (ROM 0x800E92C8, inlined into the three callers of the ROM: DeathCam, steady_move_cam, UpdateCarObj).
 *
 * The camera offset behind a car, from the car's velocity and orientation: at rest (speed below 100) the fixed offset (0, AB, -ab) in the car's
 * frame, above it the velocity mirrored and rescaled, blended between the two for speeds under 100. It also sets the view's rear-view blend.
 * The including file undefines the rom_calls.h macros of the three converted callees (mat3_mul_vec3, vec3_mul_mat3, interpolate) first; they are
 * called directly (dc-direct in its header).
 */
#ifndef REAR_CAMERA_H
#define REAR_CAMERA_H
#include "native/types.h"
#include "native/nat_bounds.h"

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
void interpolate(const f32 *a, const f32 *b, s16 n, f32 lo, f32 hi, f32 t, f32 *out);

/* `car` is the view's car record (CarData): slot at +0x35C, camera mode at +0x35D, velocity at +0x14, orientation at +0x2C. */
static void update_rear_camera(const CarData *car, f32 ab, f32 AB, f32 *camoff)
{
    f32 a;
    f32 A;
    f32 b;
    f32 B;
    f32 fact;
    f32 magvel;
    f32 at_rest[3] = { 0.0f, 0.0f, 0.0f };      /* the camera offset at rest, in world frame */
    f32 moving[3];                              /* the offset from the velocity */
    f32 tmp[3];
    s32 pl = car->slot_35C;

    if (car->render_state == 8)
        magvel = (f32)0;
    else
        magvel = sqrtf(car->dir_14[0] * car->dir_14[0] + car->dir_14[2] * car->dir_14[2]);
    if (magvel <= 1.0e2f) {
        tmp[0] = 0.0f;
        tmp[1] = AB;
        tmp[2] = -ab;
        if (car->render_state == 8) {
            at_rest[0] = tmp[0];
            at_rest[1] = tmp[1];
            at_rest[2] = tmp[2];
        } else {
            vec3_mul_mat3(tmp, at_rest, car->matrix);
        }
        at_rest[1] = fabsf(at_rest[1]);
    }
    if (magvel > (f32)1) {
        if (car->render_state == 4) {
            tmp[0] = car->V_A4[2];
            tmp[1] = car->V_A4[1];
            tmp[2] = 0.0f;
            vec3_mul_mat3(tmp, moving, car->matrix);
            moving[0] = -moving[0];
            moving[2] = -moving[2];
        } else {
            moving[0] = car->dir_14[0];
            moving[1] = car->dir_14[1];
            moving[2] = car->dir_14[2];
            if (ab < (f32)0)
                moving[1] = -moving[1];
            mat3_mul_vec3(moving, tmp, car->matrix);
            tmp[2] = fabsf(tmp[2]);
            vec3_mul_mat3(tmp, moving, car->matrix);
            moving[0] = -moving[0];
            moving[2] = -moving[2];
        }
        fact = ab / magvel;
        moving[0] = moving[0] * fact;
        moving[1] = moving[1] * fact;
        moving[2] = moving[2] * fact;
        a = moving[1];
        b = sqrtf(moving[0] * moving[0] + moving[2] * moving[2]);
        if (b > 0.001f) {
            A = (-a * AB) / ab;
            fact = (b - A) / b;
            moving[0] = moving[0] * fact;
            moving[2] = moving[2] * fact;
        }
        B = (b * AB) / ab;
        moving[1] = fabsf(B - moving[1]);
        if (magvel < 1.0e2f)
            interpolate(at_rest, moving, 3, (f32)1, 1.0e2f, magvel, moving);
    } else {
        moving[0] = at_rest[0];
        moving[1] = at_rest[1];
        moving[2] = at_rest[2];
    }
    if (car->render_state == 8)
        NAT_AT(rear_view_blend, pl).blend = 0.0f;
    else if (car->render_state == 4)
        NAT_AT(rear_view_blend, pl).blend = 1.0f - magvel / 1.0e2f;
    else if (magvel < 1.0e2f)
        NAT_AT(rear_view_blend, pl).blend = 1.0f - magvel * 0.01f;
    else
        NAT_AT(rear_view_blend, pl).blend = 0.0f;
    camoff[0] = moving[0];
    camoff[1] = moving[1];
    camoff[2] = moving[2];
}

#endif
