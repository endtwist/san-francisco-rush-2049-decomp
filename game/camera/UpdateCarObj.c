/*
 * UpdateCarObj — camera views 8 and 10, a fixed-direction or backward camera from the car.
 *
 * Computes the camera offset from the car through update_rear_camera (a
 * private copy is held in this file; see DeathCam for what it computes).
 *
 * ROM: 0x800EA2DC (280 bytes)  UpdateCarObj
 * ROM: 0x800E92C8 (788 bytes)  update_rear_camera
 *
 * dc-direct: 0x800E8D50=camera/cam_view_follow.c, 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B4C4=math/LookInDir.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c, 0x800A61B0=math/mat3_mul_vec3.c, 0x8009E820=math/vec3_mul_mat3.c, 0x800CFDEC=math/interpolate.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef UpdateCarObj             /* rom_calls.h: the registry call of this function */
#undef car_matrix_frame_scale   /* the converted functions, called directly */
#undef cam_view_follow
#undef mat3_mul_vec3
#undef vec3_mul_mat3
#undef interpolate

void car_matrix_frame_scale(const CarData *car, const f32 *vel, const f32 *mat);
void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);
void UpdateCarObj(const CarData *car, const f32 *vel, const f32 *mat, const f32 *carpos);

/* update_rear_camera (ROM 0x800E92C8, a private copy in each of its three callers): the camera offset behind a car, from its velocity and
 * orientation: at rest (speed below 100) the fixed offset (0, AB, -ab) in the car's frame, above it the velocity mirrored and rescaled, blended
 * between the two for speeds under 100. It also sets the view's rear-view blend. `car` is the view's car record (CarData): slot at +0x35C, camera
 * mode at +0x35D, velocity at +0x14, orientation at +0x2C. */
void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
void interpolate(const f32 *a, const f32 *b, s16 n, f32 lo, f32 hi, f32 t, f32 *out);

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

/* UpdateCarObj @ 0x800EA2DC: poses the car's scene node (`vel` is its position vector, `mat` its orientation) and points the view's camera at the car
 * at `carpos` from the rear offset (mirrored for camera mode 10). */
void UpdateCarObj(const CarData *car, const f32 *vel, const f32 *mat, const f32 *carpos)
{
    s32 pl = car->slot_35C;
    f32 camoff[3];

    car_matrix_frame_scale(car, vel, mat);
    if (car->render_state == 10)
        update_rear_camera(car, -NAT_AT(chase_cam_801526F8, pl).offset_axis_scale, NAT_AT(chase_cam, pl).offset_dir_scale, camoff);
    else
        update_rear_camera(car, NAT_AT(chase_cam_801526F8, pl).offset_axis_scale, NAT_AT(chase_cam, pl).offset_dir_scale, camoff);
    cam_view_follow(car, carpos, NULL, camoff);
}

PPRet pp_thunk_UpdateCarObj(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 vel[3], mat[9], carpos[3];
    u32 i;

    for (i = 0; a[1].v.i != 0 && i < 3; i++)
        vel[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; i < 9; i++)
        mat[i] = nt_rdf(a[2].v.i + 4 * i);
    for (i = 0; i < 3; i++)
        carpos[i] = nt_rdf(a[3].v.i + 4 * i);
    UpdateCarObj((const CarData *)nat_ptr(a[0].v.i), a[1].v.i != 0 ? vel : NULL, mat, carpos);
    return r;
}
const PPPortInfo pp_info_UpdateCarObj = { "UpdateCarObj", 0x800EA2DCu, "iiii", 'v', 32, pp_thunk_UpdateCarObj, 'g' };
