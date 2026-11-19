/*
 * View3Cam — camera views 2 and 3, the chase (hover) camera.
 *
 * Uses the per-view rear offsets at 0x801526E0 and 0x801526F8 (reduced by 2 and
 * 6 for a car in mode 3), grows them with the car's speed and smooths the
 * camera's follow distance and lift with the timers at 0x801551D8 and 0x80155210,
 * which rise or fall by the frame time depending on speed and the car's
 * state. car_matrix_frame_scale copies the car matrix, scales three elements by
 * the entry of 0x801106C0 chosen by 0x801613AB, and passes it to
 * scene_node_pose_set. vec3_length, vector_copy_scale (normalise) and interpolate
 * (linear blend of n floats between lo and hi) are private copies of ROM helpers.
 *
 * ROM: 0x800EA3F4 (3048 bytes)  View3Cam
 * ROM: 0x8008B3C8  vec3_length
 * ROM: 0x8008B474  vector_copy_scale
 * ROM: 0x800CFDEC  interpolate
 * ROM: 0x800E8CB8  car_matrix_frame_scale
 * Native: the car is the view's car record (CarData); the per-view tables are arrays of four (a view index outside them faults); the
 * wheel contacts and their average are the arrays wheel_contact_count / wheel_contact_avg. The ROM float constants the function reads
 * (the speed-to-offset factor 0.0025, the blend limits 0.8 / 0.6 / 0.2, the timer rates 0.9 / 0.1, the length floors 0.1 / 0.001 and the up
 * vector 0, 1, 0) are compiled in. The helpers are the converted functions, called directly.
 *
 * dc-const: 801244EC=3B23D70A,801244F0=3F19999A,801244F4=3F4CCCCD,801244F8=3E4CCCCD,801244FC=3F666666,80124500=3DCCCCCD,80124504=3DCCCCCD,80124508=3DCCCCCD,8012450C=3DCCCCCD,80124510=3DCCCCCD,80124514=3A83126F,801141BC=00000000,801141C0=3F800000,801141C4=00000000   (the rodata words compiled in)
 * dc-vary: 8015282C=42C80000,80152830=00000000,80152834=00000000; 8015282C=41F00000,80152830=00000000,80152834=00000000; 80152680=3F000000,801525F8=03000000; 80152680=3F800000,801525F8=03000000; 80152680=3FC00000,801525F8=03000000   (car 0 with a velocity of exactly 100 and exactly 30, and wheel averages at the 0.5 / 1.0 / 1.5 thresholds with three wheels down)
 * dc-direct: 0x800E8CB8=render/car_matrix_frame_scale.c, 0x8008D6B0=math/mat3_copy.c, 0x8008D6FC=render/scene_node_pose_set.c, 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c, 0x800CFDEC=math/interpolate.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef View3Cam                 /* rom_calls.h: the registry call of this function */
#undef car_matrix_frame_scale   /* the converted functions, called directly */
#undef interpolate

void car_matrix_frame_scale(const CarData *car, const f32 *vel, const f32 *mat);
void interpolate(const f32 *a, const f32 *b, s16 n, f32 lo, f32 hi, f32 t, f32 *out);
f32 pp_vec3_length(const f32 *v);
void pp_vector_copy_scale(const f32 *src, f32 *dst);
void View3Cam(const CarData *car, const f32 *vel);

/* View3Cam @ 0x800EA3F4: poses the car's scene node at `vel` (the view's position vector) and places the chase camera of view `car->slot_35C`
 * behind the car: the follow distance and lift are smoothed by the two timers, the offset direction and the up direction are blended
 * between the car's own axes and the ones taken from its velocity and the last frame's, and the view's eye, forward, right and up are set.
 * `car` is the view's car record (CarData): slot at +0x35C, camera mode at +0x35D, velocity at +0x14, orientation at +0x2C and +0x50. */
void View3Cam(const CarData *car, const f32 *vel)
{
    s32 idx = car->slot_35C;
    View *view = &NAT_AT(views, idx);
    f32 *lift = &NAT_AT(arr_80155210, idx);                              /* the lift timer, 0 .. 1 */
    f32 *follow = &NAT_AT(chase_follow_timer, idx).timer;                /* the follow distance timer, 0 .. 1 */
    s8 contacts = NAT_AT(wheel_contact_count, idx);
    f32 average = NAT_AT(wheel_contact_avg, idx);
    f32 back = NAT_AT(chase_cam_801526F8, idx).offset_axis_scale;        /* sp94: the offset behind the car */
    f32 up = NAT_AT(chase_cam, idx).offset_dir_scale;                    /* sp90: and above it */
    f32 reach, len, speed_gain, blend;
    f32 car_up[3];          /* the car's own up axis (negated third matrix row, then its second row) */
    f32 away[3] = { 0.0f, 0.0f, 0.0f };     /* the offset direction taken from the car's velocity, later the straight-up vector */
    f32 offset_dir[3];      /* the blended offset direction */
    f32 lift_dir[3];        /* the blended lift direction */
    f32 eye[3];
    s32 i;

    car_matrix_frame_scale(car, vel, &car->dr_uvs_tilt_00);
    if (car->render_state == 3) {
        back = back - 6.0f;
        up = up - 2.0f;
    }
    len = pp_vec3_length(car->dir_14);
    if (len > 100.0f)
        speed_gain = 0.25f;
    else
        speed_gain = len * 0.0025f;
    reach = sqrtf(back * back + up * up) * (1.0f + speed_gain);
    back = back * (1.0f + speed_gain);
    if (NAT_AT(arr_80152574, idx) != 0 || game_mode == 6) {
        blend = (f32)0.0;
    } else if (len < 140.0f) {
        blend = 0.8f - (len / 140.0f) * 0.6f;
    } else {
        blend = 0.2f;
    }
    NAT_AT(arr_80152574, idx) = 0;
    /* the follow timer: up with the frame time while the wheels hold the ground, ten times faster below speed 30, else down */
    if (contacts >= 3 && average > 0.5f)
        *follow = *follow + tick_dt;
    else if (len < 30.0f)
        *follow = *follow + tick_dt * 10.0f;
    else
        *follow = *follow - tick_dt;
    if (*follow < 0.0f)
        *follow = 0.0f;
    else if (*follow > 1.0f)
        *follow = 1.0f;
    /* the lift timer */
    if (contacts < 3) {
        *lift = *lift - tick_dt;
    } else {
        if (average > 1.5f)
            *lift = *lift + tick_dt * 10.0f;
        else if (average > 0.5f)
            *lift = *lift + tick_dt / (0.1f + (1.5f - average) * 0.9f);
        else
            *lift = *lift + tick_dt;
    }
    if (*lift < 0.0f)
        *lift = 0.0f;
    else if (*lift > 1.0f)
        *lift = 1.0f;
    for (i = 0; i < 3; i++)
        car_up[i] = -car->matrix[6 + i];
    /* the offset direction */
    if (*follow < 1.0f) {
        if (len < 1.0f) {
            away[0] = car_up[0];
            away[1] = car_up[1];
            away[2] = car_up[2];
        } else if (car->V_A4[2] < (f32)0 && contacts >= 3) {
            away[0] = car->dir_14[0] * ((f32)1 / len);
            away[1] = car->dir_14[1] * ((f32)1 / len);
            away[2] = car->dir_14[2] * ((f32)1 / len);
        } else {
            away[0] = car->dir_14[0] * ((f32)-1 / len);
            away[1] = car->dir_14[1] * ((f32)-1 / len);
            away[2] = car->dir_14[2] * ((f32)-1 / len);
        }
    }
    if (*follow == 0.0f) {
        offset_dir[0] = away[0];
        offset_dir[1] = away[1];
        offset_dir[2] = away[2];
    } else if (*follow == 1.0f) {
        offset_dir[0] = car_up[0];
        offset_dir[1] = car_up[1];
        offset_dir[2] = car_up[2];
    } else {
        interpolate(away, car_up, 3, 0.0f, 1.0f, *follow, offset_dir);
        len = pp_vec3_length(offset_dir);
        if (len < 0.1f) {
            offset_dir[0] = car_up[0];
            offset_dir[1] = car_up[1];
            offset_dir[2] = car_up[2];
        } else {
            offset_dir[0] = offset_dir[0] * (1.0f / len);
            offset_dir[1] = offset_dir[1] * (1.0f / len);
            offset_dir[2] = offset_dir[2] * (1.0f / len);
        }
    }
    if (blend > (f32)0) {
        arr_80155178_t *last = &NAT_AT(arr_80155178, idx);

        offset_dir[0] = offset_dir[0] * (1.0f - blend);
        offset_dir[1] = offset_dir[1] * (1.0f - blend);
        offset_dir[2] = offset_dir[2] * (1.0f - blend);
        offset_dir[0] = offset_dir[0] + last->unk_0 * blend;
        offset_dir[1] = offset_dir[1] + last->unk_4 * blend;
        offset_dir[2] = offset_dir[2] + last->unk_8 * blend;
        len = pp_vec3_length(offset_dir);
        if (len < 0.1f) {
            offset_dir[0] = car_up[0];
            offset_dir[1] = car_up[1];
            offset_dir[2] = car_up[2];
        } else {
            offset_dir[0] = offset_dir[0] * (1.0f / len);
            offset_dir[1] = offset_dir[1] * (1.0f / len);
            offset_dir[2] = offset_dir[2] * (1.0f / len);
        }
    }
    NAT_AT(arr_80155178, idx).unk_0 = offset_dir[0];
    NAT_AT(arr_80155178, idx).unk_4 = offset_dir[1];
    NAT_AT(arr_80155178, idx).unk_8 = offset_dir[2];
    /* the lift direction: from straight up (0, 1, 0) to the car's second matrix row */
    for (i = 0; i < 3; i++)
        car_up[i] = car->matrix[3 + i];
    if (*lift < 1.0f) {
        away[0] = 0.0f;
        away[1] = 1.0f;
        away[2] = 0.0f;
    }
    if (*lift == (f32)0) {
        lift_dir[0] = away[0];
        lift_dir[1] = away[1];
        lift_dir[2] = away[2];
    } else if (*lift == 1.0f) {
        lift_dir[0] = car_up[0];
        lift_dir[1] = car_up[1];
        lift_dir[2] = car_up[2];
    } else {
        interpolate(away, car_up, 3, (f32)0, 1.0f, *lift, lift_dir);
        len = pp_vec3_length(lift_dir);
        if (len < 0.1f) {
            lift_dir[0] = car_up[0];
            lift_dir[1] = car_up[1];
            lift_dir[2] = car_up[2];
        } else {
            lift_dir[0] = lift_dir[0] * (1.0f / len);
            lift_dir[1] = lift_dir[1] * (1.0f / len);
            lift_dir[2] = lift_dir[2] * (1.0f / len);
        }
    }
    if (blend > (f32)0) {
        arr_801551A8_t *last = &NAT_AT(arr_801551A8, idx);

        lift_dir[0] = lift_dir[0] * (1.0f - blend);
        lift_dir[1] = lift_dir[1] * (1.0f - blend);
        lift_dir[2] = lift_dir[2] * (1.0f - blend);
        lift_dir[0] = lift_dir[0] + last->unk_0 * blend;
        lift_dir[1] = lift_dir[1] + last->unk_4 * blend;
        lift_dir[2] = lift_dir[2] + last->unk_8 * blend;
        len = pp_vec3_length(lift_dir);
        if (len < 0.1f) {
            lift_dir[0] = car_up[0];
            lift_dir[1] = car_up[1];
            lift_dir[2] = car_up[2];
        } else {
            lift_dir[0] = lift_dir[0] * (1.0f / len);
            lift_dir[1] = lift_dir[1] * (1.0f / len);
            lift_dir[2] = lift_dir[2] * (1.0f / len);
        }
    }
    NAT_AT(arr_801551A8, idx).unk_0 = lift_dir[0];
    NAT_AT(arr_801551A8, idx).unk_4 = lift_dir[1];
    NAT_AT(arr_801551A8, idx).unk_8 = lift_dir[2];
    /* the eye: back along the offset direction, up along the lift direction; the view's forward is that offset normalised */
    eye[0] = offset_dir[0] * back;
    eye[1] = offset_dir[1] * back;
    eye[2] = offset_dir[2] * back;
    eye[0] = eye[0] + lift_dir[0] * up;
    eye[1] = eye[1] + lift_dir[1] * up;
    eye[2] = eye[2] + lift_dir[2] * up;
    pp_vector_copy_scale(eye, view->forward);
    eye[0] = view->forward[0] * reach;
    eye[1] = view->forward[1] * reach;
    eye[2] = view->forward[2] * reach;
    if (car->render_state == 2) {
        eye[0] = eye[0] + lift_dir[0] * 4.0f;
        eye[1] = eye[1] + lift_dir[1] * 4.0f;
        eye[2] = eye[2] + lift_dir[2] * 4.0f;
    } else if (car->render_state == 3) {
        eye[0] = eye[0] + lift_dir[0] * 4.0f;
        eye[1] = eye[1] + lift_dir[1] * 4.0f;
        eye[2] = eye[2] + lift_dir[2] * 4.0f;
    }
    view->v84_84[0] = vel[0] + eye[0];
    view->v84_84[1] = vel[1] + eye[1];
    view->v84_84[2] = vel[2] + eye[2];
    view->forward[0] = view->forward[0] * -1.0f;
    view->forward[1] = view->forward[1] * -1.0f;
    view->forward[2] = view->forward[2] * -1.0f;
    view->right[0] = lift_dir[1] * view->forward[2] - lift_dir[2] * view->forward[1];
    view->right[1] = lift_dir[2] * view->forward[0] - lift_dir[0] * view->forward[2];
    view->right[2] = lift_dir[0] * view->forward[1] - lift_dir[1] * view->forward[0];
    len = pp_vec3_length(view->right);
    if (len < 0.001f) {
        view->right[0] = math.default_dir[0];
        view->right[1] = math.default_dir[1];
        view->right[2] = math.default_dir[2];
    } else {
        view->right[0] = view->right[0] * (1.0f / len);
        view->right[1] = view->right[1] * (1.0f / len);
        view->right[2] = view->right[2] * (1.0f / len);
    }
    view->up[0] = view->forward[1] * view->right[2] - view->forward[2] * view->right[1];
    view->up[1] = view->forward[2] * view->right[0] - view->forward[0] * view->right[2];
    view->up[2] = view->forward[0] * view->right[1] - view->forward[1] * view->right[0];
}

PPRet pp_thunk_View3Cam(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 vel[3];
    u32 i;

    for (i = 0; i < 3; i++)
        vel[i] = nt_rdf(a[1].v.i + 4 * i);
    View3Cam((const CarData *)nat_ptr(a[0].v.i), vel);
    return r;
}
const PPPortInfo pp_info_View3Cam = { "View3Cam", 0x800EA3F4u, "ii", 'v', 32, pp_thunk_View3Cam, 'g' };
