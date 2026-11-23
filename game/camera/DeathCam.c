/*
 * DeathCam — camera view 4, the death and crash camera.
 *
 * Poses the car's scene node at `pos` with `uvs`, moves the view's smoothed eye toward the car plus a rear offset and aims the view at the car.
 * The rear offset comes from the car's velocity and orientation as in update_rear_camera (a private copy is held here): a fixed offset (ab behind,
 * AB above) turned into the car frame, blended with the mirrored velocity direction by speed. The blend factor goes to rear_view_blend[view].
 *
 * ROM: 0x800EA108 (468 bytes)  DeathCam
 * ROM: 0x800E92C8 (788 bytes)  update_rear_camera
 *
 * dc-direct: 0x8008D6FC=render/scene_node_pose_set.c, 0x8008D6B0=math/mat3_copy.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c, 0x800A61B0=math/mat3_mul_vec3.c, 0x8009E820=math/vec3_mul_mat3.c, 0x800CFDEC=math/interpolate.c
 */
#include "native/types.h"
#include "native/nat_bounds.h"

void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat);
void LookInDir(const f32 *dir, f32 (*m)[3]);
void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
void interpolate(const f32 *a, const f32 *b, s16 n, f32 lo, f32 hi, f32 t, f32 *out);
void DeathCam(const CarData *car, const f32 *pos, const f32 *uvs);

/* The view's camera eye steps to the rear offset of the car; the car's scene node is posed at `pos` with `uvs`.
 * `car` is the view's car record: view_slot, render_state (the camera mode), vel and matrix. */
void DeathCam(const CarData *car, const f32 *pos, const f32 *uvs)
{
    s32 slot = car->view_slot;
    View *view = &NAT_AT(views, slot);
    f32 *lag = &NAT_AT(view_follow_lag, slot);
    f32 camoff[3];
    f32 dir[3];
    f32 ab = 30.0f;       /* the offset behind the car */
    f32 AB = 16.0f;       /* and above it */
    f32 at_rest[3] = { 0.0f, 0.0f, 0.0f };      /* the offset at rest */
    f32 moving[3];                              /* the offset from the velocity */
    f32 tmp[3];
    f32 a, A, b, B, fact, magvel;
    s32 i;

    scene_node_pose_set((s16)car->objnum, pos, uvs);
    *lag = 0.13f;
    /* update_rear_camera (a private copy in each caller): the camera offset behind the car from its velocity and orientation: at rest
     * (speed below 100) the fixed offset (0, AB, -ab) in the car's frame, above it the velocity mirrored and rescaled, blended between the two for
     * speeds under 100; it also sets the view's rear-view blend. */
    if (car->render_state == 8)
        magvel = 0.0f;
    else
        magvel = sqrtf(car->vel[0] * car->vel[0] + car->vel[2] * car->vel[2]);
    if (magvel <= 100.0f) {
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
    if (magvel > 1.0f) {
        if (car->render_state == 4) {
            tmp[0] = car->V[2];
            tmp[1] = car->V[1];
            tmp[2] = 0.0f;
            vec3_mul_mat3(tmp, moving, car->matrix);
            moving[0] = -moving[0];
            moving[2] = -moving[2];
        } else {
            moving[0] = car->vel[0];
            moving[1] = car->vel[1];
            moving[2] = car->vel[2];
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
        if (magvel < 100.0f)
            interpolate(at_rest, moving, 3, 1.0f, 100.0f, magvel, moving);
    } else {
        moving[0] = at_rest[0];
        moving[1] = at_rest[1];
        moving[2] = at_rest[2];
    }
    if (car->render_state == 8)
        NAT_AT(rear_view_blend, slot).blend = 0.0f;
    else if (car->render_state == 4)
        NAT_AT(rear_view_blend, slot).blend = 1.0f - magvel / 100.0f;
    else if (magvel < 100.0f)
        NAT_AT(rear_view_blend, slot).blend = 1.0f - magvel * 0.01f;
    else
        NAT_AT(rear_view_blend, slot).blend = 0.0f;
    camoff[0] = moving[0];
    camoff[1] = moving[1];
    camoff[2] = moving[2];
    for (i = 0; i < 3; i++)
        view->eye_smoothed[i] = view->eye_smoothed[i] * (1.0f - *lag) + (pos[i] + camoff[i]) * *lag;
    for (i = 0; i < 3; i++)
        dir[i] = pos[i] - view->eye_smoothed[i];
    LookInDir(dir, (f32 (*)[3])view->right);
}
